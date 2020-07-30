#ifndef LOG_H
#define LOG_H

#include<common.h>
#include<buffer.h>
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include <stdarg.h>
#define LOGE(fmt,...) printf(fmt,__VA_ARGS__)
#define LINKED_LOG(code,msg) Log::push_format_log("Error code:%d Error info:%s",code,msg)
class Log {
    //Values for log recording
    static int LOG_LEVEL;
    static int LOG_MAX;
    static int LOG_CURRENT;
    static unsigned char log_buffer[512];
    static unsigned char **log_queue;
    static char *total_log;
public:
    static void init();

    static void push_format_log(const char *fmt, ...);

    static void push_log(const char *msg);

    static char *get_all_log();

    //static void VM_avlog_callback(void *ptr, int level, const char *fmt, va_list vargs);
};

#endif