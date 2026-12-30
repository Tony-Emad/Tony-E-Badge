/* Host-test stand-in: only what tony_fitpro.h needs to compile. No JPEG is decoded. */
#include <stddef.h>
#include <stdint.h>
typedef enum { JDR_OK, JDR_FMT1 = 6 } JRESULT;
typedef struct { uint16_t left, right, top, bottom; } JRECT;
typedef struct { uint16_t width, height; void *device; } JDEC;
static JRESULT jd_prepare(JDEC *j, size_t (*in)(JDEC *, uint8_t *, size_t), void *p, size_t n, void *d)
{ (void)j; (void)in; (void)p; (void)n; (void)d; return JDR_FMT1; }
static JRESULT jd_decomp(JDEC *j, int (*out)(JDEC *, void *, JRECT *), uint8_t s)
{ (void)j; (void)out; (void)s; return JDR_FMT1; }
