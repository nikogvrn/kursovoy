#include <stdio.h>

typedef enum {
    READ_OK,
    READ_EOF,
    READ_ERROR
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

MeasurementStatus process_measurement(
    double x,
    double niz_gr,
    double verh_gr,
    double* q,
    ProcessState* sost_status
);

void read_control_params(double* baz_q, double* otklon_pct);
ReadStatus read_measurement(FILE* fail_vh, double* x);
double calculate_q(double x);
ProcessState determine_state(double q, double niz_gr, double verh_gr);
int process_file(double baz_q, double otklon_pct);
