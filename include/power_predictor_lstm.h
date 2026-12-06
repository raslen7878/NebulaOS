#ifndef __POWER_PREDICTOR_LSTM_H__
#define __POWER_PREDICTOR_LSTM_H__

#include <types.h>

#define LSTM_SEQUENCE_LENGTH 24       /* 24-hour historical data */
#define LSTM_FORECAST_HORIZON 6       /* Predict next 6 hours */
#define LSTM_HIDDEN_UNITS 64
#define LSTM_LAYERS 2

/* LSTM Cell structure */
typedef struct {
    float *weights_input;           /* Input weights */
    float *weights_hidden;          /* Hidden state weights */
    float *bias;                    /* Biases */
    float *hidden_state;            /* Hidden state */
    float *cell_state;              /* Cell state */
} lstm_cell_t;

/* LSTM Network structure */
typedef struct {
    lstm_cell_t layers[LSTM_LAYERS];
    uint32_t sequence_length;
    uint32_t forecast_horizon;
    uint32_t hidden_units;
    float learning_rate;
    uint32_t epochs_trained;
    uint8_t trained;
} lstm_network_t;

/* Power prediction result */
typedef struct {
    uint32_t predicted_power[LSTM_FORECAST_HORIZON];  /* Power in mW for each hour */
    float confidence[LSTM_FORECAST_HORIZON];           /* Confidence 0.0-1.0 */
    uint32_t mape;                                     /* Mean Absolute Percentage Error */
} lstm_prediction_t;

/* Training data */
typedef struct {
    uint32_t timestamp;
    uint32_t power_consumption;
    uint32_t temperature;
    uint32_t cpu_load;
    uint32_t memory_usage;
} lstm_training_sample_t;

/* Function declarations */
int lstm_init(void);
int lstm_create_network(lstm_network_t *net);
int lstm_destroy_network(lstm_network_t *net);

/* Training */
int lstm_add_training_sample(lstm_training_sample_t *sample);
int lstm_train(uint32_t epochs);
int lstm_train_online(lstm_training_sample_t *sample);

/* Prediction */
lstm_prediction_t lstm_predict_power(void);
uint32_t lstm_predict_peak_hour(void);
uint32_t lstm_predict_minimum_power(void);
uint32_t lstm_predict_maximum_power(void);

/* Feature extraction */
uint32_t lstm_extract_hour_of_day(void);
uint32_t lstm_extract_day_of_week(void);
uint32_t lstm_extract_cpu_load_trend(void);
uint32_t lstm_extract_temperature_trend(void);

/* Model management */
int lstm_save_model(const char *filename);
int lstm_load_model(const char *filename);
int lstm_reset_model(void);

/* Evaluation */
float lstm_calculate_mape(void);
float lstm_calculate_rmse(void);
float lstm_calculate_mae(void);

/* Status */
typedef struct {
    uint8_t initialized;
    uint8_t trained;
    uint32_t samples_collected;
    uint32_t accuracy_percent;
    float mape_percent;
} lstm_status_t;

lstm_status_t lstm_get_status(void);
void lstm_dump_statistics(void);

#endif /* __POWER_PREDICTOR_LSTM_H__ */
