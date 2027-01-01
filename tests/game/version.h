#if ROUTE == 1
#define VERSION_NUMBERS 1,0,0,0
#define PRODUCT_VERSION "1.0.0.0"
#define DESTINATION "North Pier"
#elif ROUTE == 2
#define VERSION_NUMBERS 1,1,0,0
#define PRODUCT_VERSION "1.1.0.0"
#define DESTINATION "South Pier"
#else
#error Select ROUTE 1 or 2
#endif
