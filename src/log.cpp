#include<log.h>

int Log::LOG_LEVEL = 0;
int Log::LOG_MAX = 256;
int Log::LOG_CURRENT = 0;
unsigned char **Log::log_queue = NULL;
char *Log::total_log = NULL;
unsigned char Log::log_buffer[512] = {0};

void Log::init() {
    //av_log_set_level(AV_LOG_TRACE);
    //av_log_set_callback(VM_avlog_callback);
}

void Log::push_format_log(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsprintf((char *) log_buffer, fmt, args);
    push_log((char *) log_buffer);
    va_end(args);
}

void Log::push_log(const char *msg) {
    LOGE("%s", msg);
    if (msg == NULL)return;
    if (log_queue == NULL) {
        //First time alloc mem
        log_queue = (unsigned char **) malloc(sizeof(unsigned char *) * LOG_MAX);
        for (int i = 0; i < LOG_MAX; i++)
            log_queue[i] = NULL;
    }
    int len = strlen(msg);
    if (log_queue[LOG_CURRENT] == NULL) {
        log_queue[LOG_CURRENT] = (unsigned char *) malloc(sizeof(unsigned char) * len + 1);
    } else {
        free(log_queue[LOG_CURRENT]);
        log_queue[LOG_CURRENT] = (unsigned char *) malloc(sizeof(unsigned char) * len + 1);
    }
    strcpy((char *) (log_queue[LOG_CURRENT]), msg);
    LOG_CURRENT = (LOG_CURRENT + 1) % LOG_MAX;
}

char *Log::get_all_log() {
    if (total_log != NULL) {
        free(total_log);
    }
    int index = 0;
    int total_len = 0;

    if (log_queue == NULL) {
        return "No log.\n";
    }

    while (log_queue[(LOG_CURRENT + index) % LOG_MAX] != NULL && index < LOG_MAX) {
        total_len += strlen((const char *) log_queue[(LOG_CURRENT + index) % LOG_MAX]);
        index++;
    }
    int current_len = 0;
    total_log = (char *) malloc(sizeof(char) * total_len + 1);
    for (int i = 0; i < index; i++) {
        strcpy((char *) (total_log + current_len),
               (const char *) log_queue[(LOG_CURRENT + i) % LOG_MAX]);
        current_len += strlen((const char *) log_queue[(LOG_CURRENT + i) % LOG_MAX]);
    }
    return total_log;
}

/*void Log::VM_avlog_callback(void *ptr, int level, const char *fmt, va_list vargs) {
    vsprintf((char *) logBuffer, fmt, vargs);
    push_log((char *) logBuffer);
}*/