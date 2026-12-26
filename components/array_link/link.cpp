#include "link.h"
#include "reference.h"
#include "esphome/components/esp32/gpio.h"
#include "esphome/core/log.h"
#include "esphome/components/array_bus/frame.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_timer.h"
namespace esphome::array_link {
using namespace britton;
static Reference fifo;
static esp32::ESP32InternalGPIOPin ready_pin;
static std::atomic<unsigned> edge_us{0}, dma_us{0}, samples{0};
static void IRAM_ATTR ready_edge(void *) { edge_us.store(esp_timer_get_time()); }
static bool IRAM_ATTR received(i2s_chan_handle_t,i2s_event_data_t *,void *) {
  dma_us.store(esp_timer_get_time());
  samples.fetch_add(16);  // 48 stereo frames per descriptor, decimated 3:1
  return false;
}
static std::atomic<unsigned> lost_dma{0}, partial{0}, frames{0}, gaps{0}, bad{0}, depth{0}, starved{0};
static std::atomic<int> correction{0};
static bool IRAM_ATTR overrun(i2s_chan_handle_t, i2s_event_data_t *, void *) {
  ++lost_dma;
  return false;
}
static DMA_ATTR Frame tx,rx;
static constexpr auto READY=GPIO_NUM_17;

// Observe the actual output after mixing, resampling and software volume.
// GPIO1,2,15 are passive jumpers from BCLK, WS, DATA respectively.
static i2s_chan_handle_t reference_input() {
  i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1,I2S_ROLE_SLAVE);
  cfg.dma_frame_num=48;
  cfg.dma_desc_num=16;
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
  i2s_event_callbacks_t cb{};
  cb.on_recv=received;
  cb.on_recv_q_ovf=overrun;
  ESP_ERROR_CHECK(i2s_channel_register_event_callback(input,&cb,nullptr));
  ESP_ERROR_CHECK(i2s_channel_enable(input));
  return input;
}

static void drain(void *) {
  auto input=reference_input();
  Decimator filter;
  int16_t buf[96];
  unsigned lost=0;
  bool playing=false;
  while(true) {
    size_t got=0;
    auto err=i2s_channel_read(input,buf,sizeof(buf),&got,6);
    if(err!=ESP_OK || got!=sizeof(buf) || lost!=lost_dma.load()) {
      if(got || err!=ESP_ERR_TIMEOUT) ++partial;
      lost=lost_dma.load();
      if(playing) { ++fifo.epoch; filter=Decimator{}; playing=false; }
      if(err!=ESP_OK && err!=ESP_ERR_TIMEOUT) vTaskDelay(1);
      continue;
    }
    playing=true;
    float x;
    for(int i=0;i<96;i+=2)
      if(filter.feed((buf[i]+buf[i+1])*.5f,x)) fifo.push(x);
  }
}

void Link::setup() {
  ready_pin.set_pin(READY);
  ready_pin.set_flags(gpio::FLAG_INPUT | gpio::FLAG_PULLDOWN);
  ready_pin.setup();
  ready_pin.attach_interrupt<void>(ready_edge,nullptr,gpio::INTERRUPT_RISING_EDGE);
  if(xTaskCreatePinnedToCore(drain,"ref_rx",6144,nullptr,9,nullptr,1)!=pdPASS) {
    mark_failed();
    return;
  }
  if(xTaskCreatePinnedToCore([](void *arg){ static_cast<Link *>(arg)->run(); },
                             "array_link",6144,this,7,nullptr,1)!=pdPASS) mark_failed();
}
void Link::start() { listeners_++; }
void Link::stop() {
  unsigned n=listeners_.load();
  while(n && !listeners_.compare_exchange_weak(n,n-1)) {}
}
void Link::loop() {
  static uint32_t report=0;
  auto now=uint32_t(esp_timer_get_time()/1000);
  if(now-report>=10000) {
    report=now;
    ESP_LOGI("array","frames=%u gaps=%u bad=%u partial=%u dma=%u full=%u under=%u depth=%u ppm=%d",
      frames.load(),gaps.load(),bad.load(),partial.load(),lost_dma.load(),fifo.overflow.load(),
      starved.load(),depth.load(),correction.load());
  }
  state_=listeners_.load() && online() ? microphone::STATE_RUNNING : microphone::STATE_STOPPED;
}
bool Link::online() const {
  uint32_t stamp=last_ms_.load();
  return stamp && uint32_t(esp_timer_get_time()/1000)-stamp<150;
}
void Link::run() {
  spi_bus_config_t pins{};
  pins.sclk_io_num=39; pins.mosi_io_num=40; pins.miso_io_num=41;
  pins.quadwp_io_num=pins.quadhd_io_num=-1;
  spi_device_interface_config_t dev{};
  dev.mode=1; dev.spics_io_num=42; dev.clock_speed_hz=8000000; dev.queue_size=1;
  spi_device_handle_t spi=nullptr;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST,&pins,SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI3_HOST,&dev,&spi));
  spi_transaction_t t{};
  t.length=sizeof(tx)*8; t.tx_buffer=&tx; t.rx_buffer=&rx;
  uint32_t seq=0,last=0;
  int64_t good=0;
  bool synced=false;
  while(true) {
    vTaskDelay(1);
    int64_t elapsed=esp_timer_get_time()-good;
    if(gpio_get_level(GPIO_NUM_9) || elapsed>=30000) {
      synced=false;
      fifo.flush();
      if(gpio_get_level(GPIO_NUM_9)) { good=0; last_ms_.store(0); continue; }
    }
    if(!gpio_get_level(READY)) continue;
    unsigned position, stamp;
    do {
      position=samples.load();
      stamp=dma_us.load();
    } while(position!=samples.load());
    bool have=synced && fifo.read(tx.samples,position,int32_t(edge_us.load()-stamp));
    depth.store(fifo.fill);
    starved.store(fifo.underrun);
    correction.store(int(fifo.ppm));
    if(!have) std::fill_n(tx.samples,N,0);
    // Sequence is a 16 kHz output sample counter, including clock-off frames.
    tx.seal(have ? REF : SILENT,seq);
    seq+=N;
    if(spi_device_transmit(spi,&t)!=ESP_OK || !rx.valid(MIC)) {
      ++bad; synced=false; fifo.flush(); good=0; continue;
    }
    int64_t now=esp_timer_get_time();
    // Discard any frame left armed across a restart or a stalled bus.
    bool current=good && now-good<30000 && rx.seq==last+1;
    if(!current) {
      if(good) ++gaps;
      fifo.flush();
    }
    ++frames;
    synced=current;
    good=now; last=rx.seq;
    if(current) last_ms_.store(now/1000);
    if(current && listeners_.load() && !gpio_get_level(GPIO_NUM_9))
      publish_audio_({reinterpret_cast<uint8_t *>(rx.samples),sizeof(rx.samples)},audio_stream_info_);
  }
}
}
