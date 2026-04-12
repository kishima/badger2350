#ifndef MRBC_SRC_HAL_H_
#define MRBC_SRC_HAL_H_

#ifdef __cplusplus
extern "C" {
#endif

void hal_init(void);
void hal_enable_irq(void);
void hal_disable_irq(void);
#define hal_idle_cpu() __asm volatile("wfi")

int hal_write(int fd, const void *buf, int nbytes);
int hal_flush(int fd);
void hal_abort(const char *s);

#ifdef __cplusplus
}
#endif

#endif
