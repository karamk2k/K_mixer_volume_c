#ifndef K_MIXER_H
#define K_MIXER_H

#include <pulse/pulseaudio.h>
#include <pthread.h>
#include <stdint.h>

typedef struct { char *name; uint32_t index; float volume; } app_t;
typedef struct { app_t *apps; int count; } apps_list;

extern apps_list global_apps;
extern pthread_mutex_t apps_mutex;
extern pa_mainloop *pa_ml;
extern pa_context *pa_ctx;

void context_state_cb(pa_context *c, void *userdata);
void sink_input_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata);
void subscribe_cb(pa_context *c, pa_subscription_event_type_t t, uint32_t idx, void *userdata);
void add_or_update_app(const char *name, uint32_t index, float volume);
void free_apps();
void set_app_volume(uint32_t index, float volume_percent);
void set_volume_cb(pa_context *c, int success, void *userdata);
void *pulse_mainloop(void *arg);
void *input_handler(void *arg);

#endif // K_MIXER_H
