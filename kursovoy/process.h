#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>

typedef enum {
    READ_OK,
    READ_EOF,
    READ_ERROR,
    READ_IO_ERROR
} ReadStatus;

typedef enum {
    STATE_NORMAL,
    STATE_WARNING_LOW,
    STATE_WARNING_HIGH
} ProcessState;

typedef enum {
    MEASUREMENT_OK,
    MEASUREMENT_OUT_OF_RANGE,
    MEASUREMENT_FORMULA_UNDEFINED
} MeasurementStatus;

typedef enum {
    INPUT_FROM_FILE,
    INPUT_FROM_STDIN
} InputMode;

typedef struct {
    double baz_q;
    double otklon_pct;
} ControlParams;

typedef struct {
    MeasurementStatus measurement_status;
    double q;
    ProcessState sost_status;
} MeasurementResult;

ControlParams read_control_params(void);
ReadStatus read_measurement(FILE* fail_vh, double* x);
double calculate_q(double x);
ProcessState determine_state(double q, double niz_gr, double verh_gr);

MeasurementResult process_measurement(
    double x,
    double niz_gr,
    double verh_gr
);

int process_file(
    InputMode input_mode,
    const char* input_file_name,
    const char* output_file_name,
    ControlParams params
);

#endif