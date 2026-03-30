/* Hugh's you-beaut timing functions */

#define TIME(x) {(void) times(&x);}
#define STOP(x, y) ((1000.0 * ( ( x.tms_utime + x.tms_stime )  - ( y.tms_utime + y.tms_stime ) ) / ( (double) CLK_TCK)))

#define NON_SOL_TIME(x) {(void) getrusage(RUSAGE_SELF, &x);}
#define NON_SOL_STOP(x, y) ( (x.ru_utime.tv_sec - y.ru_utime.tv_sec ) + 0.000001*( x.ru_utime.tv_usec - y.ru_utime.tv_usec ))
