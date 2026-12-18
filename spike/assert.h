// configASSERT que informa o arquivo e a linha em vez de travar em silêncio. É
// incluído antes do FreeRTOSConfig.h, pelo spike/run.sh, com -include.
#ifndef SPIKE_ASSERT_H_
#define SPIKE_ASSERT_H_

#ifndef __ASSEMBLER__
#ifdef __cplusplus
extern "C" {
#endif
void SpikeAssertFailed(const char* file, int line);
#ifdef __cplusplus
}
#endif
#define configASSERT(x)                            \
    do {                                           \
        if ((x) == 0) {                            \
            SpikeAssertFailed(__FILE__, __LINE__); \
        }                                          \
    } while (0)
#endif

#endif  // SPIKE_ASSERT_H_
