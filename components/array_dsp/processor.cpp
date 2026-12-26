#include "processor.h"
#include "frontend.h"
#include "driver/i2s_std.h"
#include "driver/spi_slave.h"
#include "driver/gpio.h"
#include "esphome/core/log.h"
#include "esp_timer.h"
#include <atomic>
#include "esp_attr.h"

namespace esphome::array_dsp {
using namespace britton;
static DMA_ATTR Frame tx,rx;
static constexpr auto READY=GPIO_NUM_18;
static void IRAM_ATTR armed(spi_slave_transaction_t *) { gpio_set_level(READY,1); }
static void IRAM_ATTR done(spi_slave_transaction_t *) { gpio_set_level(READY,0); }

static std::atomic<unsigned> overflow{0};
static bool IRAM_ATTR lost(i2s_chan_handle_t,i2s_event_data_t *,void *) {
  ++overflow;
  return false;
}
static i2s_chan_handle_t input(bool primary) {
  i2s_chan_handle_t chan=nullptr;
  i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(primary?I2S_NUM_0:I2S_NUM_1,
                                                   primary?I2S_ROLE_MASTER:I2S_ROLE_SLAVE);
  cfg.dma_frame_num=N;
  ESP_ERROR_CHECK(i2s_new_channel(&cfg,nullptr,&chan));
  i2s_std_config_t fmt{};
  fmt.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);
  fmt.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO);
  fmt.gpio_cfg.mclk=fmt.gpio_cfg.dout=I2S_GPIO_UNUSED;
  fmt.gpio_cfg.bclk=primary?GPIO_NUM_4:GPIO_NUM_8;
  fmt.gpio_cfg.ws=primary?GPIO_NUM_5:GPIO_NUM_9;
  fmt.gpio_cfg.din=primary?GPIO_NUM_6:GPIO_NUM_7;
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(chan,&fmt));
  i2s_event_callbacks_t cb{};
  cb.on_recv_q_ovf=lost;
  ESP_ERROR_CHECK(i2s_channel_register_event_callback(chan,&cb,nullptr));
  return chan;
}
static void capture(void *) {
  auto a=input(true), b=input(false);
  ESP_ERROR_CHECK(i2s_channel_enable(b));
  ESP_ERROR_CHECK(i2s_channel_enable(a));
  static FrontEnd dsp;
  static int32_t pair[N*2],third[N*2];
  static int16_t audio[N];
  static StereoBlock reference;
  uint32_t seq=0, errors=0, previous=0;
  bool playing=false;
  unsigned worst=0, over_budget=0, resyncs=0;
  int peaks[3]{};
  spi_slave_transaction_t t{};
  t.length=sizeof(tx)*8;
  t.tx_buffer=&tx;
  t.rx_buffer=&rx;
  bool pending=false;
  while(true) {
    size_t l=0,r=0;
    ESP_ERROR_CHECK(i2s_channel_read(a,pair,sizeof(pair),&l,100));
    ESP_ERROR_CHECK(i2s_channel_read(b,third,sizeof(third),&r,100));
    if(l!=sizeof(pair)||r!=sizeof(third)||overflow.exchange(0)) {
      // Recreate both receivers together so one cannot stay a block behind.
      ESP_LOGE("array","Microphone DMA discontinuity, restarting both receivers");
      esp_restart();
    }
    int64_t started=esp_timer_get_time();
    bool present=false;
    spi_slave_transaction_t *result=nullptr;
    if(pending && spi_slave_get_trans_result(SPI2_HOST,&result,0)==ESP_OK) {
      pending=false;
      if(t.trans_len==t.length && seq-tx.seq==1 && (rx.valid(REF)||rx.valid(SILENT))) {
        present=rx.kind==REF;
        if(present) {
          if(playing && rx.seq!=previous+N) { ++errors; dsp.discontinuity(); }
          reference=rx.audio;  // Snapshot both planes before rearming DMA.
        }
        previous=rx.seq;
      } else errors++;
    }
    // Queue the previous output before variable-cost DSP work. READY tracks RX cadence.
    if(!pending) {
      std::copy_n(audio,N,tx.audio.left);
      tx.seal(MIC,seq);
      ESP_ERROR_CHECK(spi_slave_queue_trans(SPI2_HOST,&t,portMAX_DELAY));
      pending=true;
    } else errors++;
    if(!present && playing) { dsp.discontinuity(); ++resyncs; }
    if(!present) reference={};
    playing=present;
    for(int i=0;i<N;i++) {
      peaks[0]=std::max<int>(peaks[0],std::abs(pair[2*i]>>16));
      peaks[1]=std::max<int>(peaks[1],std::abs(pair[2*i+1]>>16));
      peaks[2]=std::max<int>(peaks[2],std::abs(third[2*i]>>16));
    }
    dsp.process(pair,third,reference,audio);
    const unsigned cost=esp_timer_get_time()-started;
    worst=std::max(worst,cost);
    if(cost>=10000) ++over_budget;
    if(++seq%1000==0) {
      ESP_LOGI("array","blocks=%u late/bad=%u max_us=%u slow=%u resync=%u offset=%d/%d peaks=%d/%d/%d lags=%d,%d",
               unsigned(seq),unsigned(errors),worst,over_budget,resyncs,dsp.left.offset,dsp.right.offset,
               peaks[0],peaks[1],peaks[2],dsp.shift[1],dsp.shift[2]);
      std::fill_n(peaks,3,0); worst=0;
    }
  }
}
void Processor::setup() {
  gpio_set_direction(READY,GPIO_MODE_OUTPUT);
  gpio_set_level(READY,0);
  gpio_set_pull_mode(GPIO_NUM_10,GPIO_PULLUP_ONLY);
  spi_bus_config_t pins{};
  pins.sclk_io_num=12; pins.mosi_io_num=11; pins.miso_io_num=13;
  pins.quadwp_io_num=pins.quadhd_io_num=-1;
  spi_slave_interface_config_t spi{};
  spi.mode=1; spi.spics_io_num=10; spi.queue_size=1;
  spi.post_setup_cb=armed; spi.post_trans_cb=done;
  ESP_ERROR_CHECK(spi_slave_initialize(SPI2_HOST,&pins,&spi,SPI_DMA_CH_AUTO));
  if(xTaskCreatePinnedToCore(capture,"array",8192,nullptr,8,nullptr,1)!=pdPASS) mark_failed();
}
}
