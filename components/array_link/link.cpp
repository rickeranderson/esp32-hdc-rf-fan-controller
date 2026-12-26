#include "link.h"
#include "esphome/components/array_bus/frame.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_timer.h"
namespace esphome::array_link {
using namespace britton;
static DMA_ATTR Frame tx,rx;
static constexpr auto READY=GPIO_NUM_17;

// Observe the actual output after mixing, resampling and software volume.
// GPIO1,2,15 are passive jumpers from BCLK, WS, DATA respectively.
static i2s_chan_handle_t reference_input() {
  i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1,I2S_ROLE_SLAVE);
  cfg.dma_frame_num=120;
  cfg.dma_desc_num=8;
  i2s_chan_handle_t input=nullptr;
  ESP_ERROR_CHECK(i2s_new_channel(&cfg,nullptr,&input));
  i2s_std_config_t fmt{};
  fmt.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(48000);
  fmt.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
  fmt.gpio_cfg.mclk=fmt.gpio_cfg.dout=I2S_GPIO_UNUSED;
  fmt.gpio_cfg.bclk=GPIO_NUM_1;
  fmt.gpio_cfg.ws=GPIO_NUM_2;
  fmt.gpio_cfg.din=GPIO_NUM_15;
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(input,&fmt));
  ESP_ERROR_CHECK(i2s_channel_enable(input));
  return input;
}

void Link::setup() {
  if(xTaskCreatePinnedToCore([](void *arg){ static_cast<Link *>(arg)->run(); },
                             "array_link",6144,this,7,nullptr,1)!=pdPASS) mark_failed();
}
void Link::start() { listeners_++; }
void Link::stop() {
  unsigned n=listeners_.load();
  while(n && !listeners_.compare_exchange_weak(n,n-1)) {}
}
void Link::loop() {
  state_=listeners_.load() ? microphone::STATE_RUNNING : microphone::STATE_STOPPED;
}
bool Link::online() const {
  uint32_t stamp=last_ms_.load();
  return stamp && uint32_t(esp_timer_get_time()/1000)-stamp<150;
}
void Link::run() {
  auto input=reference_input();
  spi_bus_config_t pins{};
  pins.sclk_io_num=39; pins.mosi_io_num=40; pins.miso_io_num=41;
  pins.quadwp_io_num=pins.quadhd_io_num=-1;
  spi_device_interface_config_t dev{};
  dev.mode=1; dev.spics_io_num=42; dev.clock_speed_hz=8000000; dev.queue_size=1;
  spi_device_handle_t spi=nullptr;
  gpio_set_direction(READY,GPIO_MODE_INPUT);
  gpio_set_pull_mode(READY,GPIO_PULLDOWN_ONLY);
  ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST,&pins,SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI3_HOST,&dev,&spi));
  spi_transaction_t t{};
  t.length=sizeof(tx)*8; t.tx_buffer=&tx; t.rx_buffer=&rx;
  uint32_t seq=0,last=0;
  int64_t good=0;
  static int16_t stereo[N*6];
  while(true) {
    vTaskDelay(1);
    if(!gpio_get_level(READY) || gpio_get_level(GPIO_NUM_9)) continue;
    size_t got=0;
    i2s_channel_read(input,stereo,sizeof(stereo),&got,0);
    for(int i=0;i<N;i++) {
      int sum=0;
      for(int j=0;j<6;j++) {
        int k=6*i+j;
        if(k<int(got/2)) sum+=stereo[k];
      }
      tx.samples[i]=sum/6;
    }
    tx.seal(REF,seq++);
    if(spi_device_transmit(spi,&t)!=ESP_OK || !rx.valid(MIC)) continue;
    int64_t now=esp_timer_get_time();
    // Discard any frame left armed across a restart or a stalled bus.
    bool current=good && now-good<30000 && rx.seq==last+1;
    good=now; last=rx.seq;
    if(current) last_ms_.store(now/1000);
    if(current && listeners_.load() && !gpio_get_level(GPIO_NUM_9))
      publish_audio_({reinterpret_cast<uint8_t *>(rx.samples),sizeof(rx.samples)},audio_stream_info_);
  }
}
}
