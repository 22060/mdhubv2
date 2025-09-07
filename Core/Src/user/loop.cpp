#include "main.h"
extern ADC_HandleTypeDef hadc1;

extern FDCAN_HandleTypeDef hfdcan1;
extern FDCAN_HandleTypeDef hfdcan2;

extern I2C_HandleTypeDef hi2c2;

extern SPI_HandleTypeDef hspi2;

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim15;

extern UART_HandleTypeDef huart3;

extern PCD_HandleTypeDef hpcd_USB_DRD_FS;
extern "C" void setup()
{
    HAL_Delay(1000);

    FDCAN_FilterTypeDef filterConfig;

    filterConfig.IdType = FDCAN_STANDARD_ID;             // 標準ID（11bit）
    filterConfig.FilterIndex = 0;                        // フィルタ番号
    filterConfig.FilterType = FDCAN_FILTER_MASK;         // マスクモード
    filterConfig.FilterConfig = FDCAN_FILTER_TO_RXFIFO0; // FIFO0に受信割り当て

    // 11bit ID → 下位11bitのみ有効（他は無視される）
    // FDCANではIDそのまま（左シフト不要）
    filterConfig.FilterID1 = 0x012; // フィルタID
    filterConfig.FilterID2 = 0x7FF; // マスク（完全一致）

    HAL_FDCAN_ConfigFilter(&hfdcan2, &filterConfig);

    HAL_FDCAN_Start(&hfdcan2);

    // FIFO0 メッセージペンディング割り込み有効化
    HAL_FDCAN_ActivateNotification(&hfdcan2, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);

    // HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);

    // TIM3,4初期化(PWM生成)
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
    // TIM15,2初期化(PWM生成)
    HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
}
char mailbox;
char buffer[50];
unsigned long timer_50ms = 0; // Initialize timer_50ms
uint32_t oldrec = 0;
int flag = 0;
extern "C" void loop()
{
    // ch4をlow,ch3をhighにすることで、正転
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 800);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0);
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_4, 999);
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_3, 0);
    // ch2をlow,ch1をhighにすることで、正転
    __HAL_TIM_SET_COMPARE(&htim15, TIM_CHANNEL_2, 999);
    __HAL_TIM_SET_COMPARE(&htim15, TIM_CHANNEL_1, 500);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 999);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 500);
    FDCAN_TxHeaderTypeDef TxHeader;
    uint8_t data[8] = {0x0E, 0xD0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // DLC=8に合わせて埋める

    // ヘッダの設定
    TxHeader.Identifier = 0x200;             // 標準ID 0x13
    TxHeader.IdType = FDCAN_STANDARD_ID;     // 標準ID
    TxHeader.TxFrameType = FDCAN_DATA_FRAME; // データフレーム
    TxHeader.DataLength = FDCAN_DLC_BYTES_8; // データ長：8バイト
    TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    TxHeader.BitRateSwitch = FDCAN_BRS_OFF; // FD CANの高速通信なし
    TxHeader.FDFormat = FDCAN_CLASSIC_CAN;  // Classic CAN形式
    TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    TxHeader.MessageMarker = 0;

    // 送信（エラー時は HAL_ERROR を返す）
    if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &TxHeader, data) != HAL_OK)
    {
        // 送信失敗時のエラーハンドリング（必要に応じて）
        HAL_UART_Transmit(&huart3, (uint8_t *)"CAN送信失敗\r\n", 14, HAL_MAX_DELAY);
    }

    HAL_Delay(100); // 短いディレイ（必須ではないがタイミング調整に使える）
}
