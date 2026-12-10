#ifndef __APP_MAIN_H
#define __APP_MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* 业务入口。调度器起来之后由 defaultTask 调用 */
void AppInit(void);
void AppLoop(void);

#ifdef __cplusplus
}
#endif

#endif
