#include "k_mixer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pulse/pulseaudio.h>
#include <pthread.h>

apps_list global_apps = {NULL, 0};
pthread_mutex_t apps_mutex = PTHREAD_MUTEX_INITIALIZER;
pa_mainloop *pa_ml = NULL;
pa_context *pa_ctx = NULL;

void *pulse_mainloop(void *arg) {
    while (1) {
        pa_mainloop_iterate(pa_ml, 1, NULL);
    }
    return NULL;
}

void *input_handler(void *arg) {
    char line[128];
    while (1) {
        printf("> ");
        if (!fgets(line, sizeof(line), stdin)) continue;
        // Remove trailing newline
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) == 0 || strcmp(line, "quit") == 0 || strcmp(line, "-q") == 0) {
            printf("Exiting...\n");
            exit(0);
        }
        int choice;
        float vol;
        if (sscanf(line, "%d %f", &choice, &vol) != 2) continue;

        pthread_mutex_lock(&apps_mutex);
        if (choice < 1 || choice > global_apps.count) {
            printf("[ERROR] Invalid choice!\n");
            pthread_mutex_unlock(&apps_mutex);
            continue;
        }
        uint32_t index = global_apps.apps[choice - 1].index;
        pthread_mutex_unlock(&apps_mutex);

        set_app_volume(index, vol);
    }
    return NULL;
}

void context_state_cb(pa_context *c, void *userdata) {
    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_READY:
            printf("[DEBUG] Connected!\n");
            pa_context_set_subscribe_callback(pa_ctx, subscribe_cb, NULL);
            pa_context_subscribe(pa_ctx, PA_SUBSCRIPTION_MASK_SINK_INPUT, NULL, NULL);
            pa_context_get_sink_input_info_list(pa_ctx, sink_input_cb, NULL);
            break;
        case PA_CONTEXT_FAILED:
            fprintf(stderr, "[ERROR] Connection failed: %s\n", pa_strerror(pa_context_errno(c)));
            exit(1);
        case PA_CONTEXT_TERMINATED:
            exit(0);
        default: break;
    }
}

void subscribe_cb(pa_context *c, pa_subscription_event_type_t t, uint32_t idx, void *userdata) {
    pa_context_get_sink_input_info(c, idx, sink_input_cb, NULL);
}

void sink_input_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata) {
    if (!i) return;
    const char *name = pa_proplist_gets(i->proplist, PA_PROP_APPLICATION_NAME);
    float volume = (i->volume.values[0] / (float)PA_VOLUME_NORM) * 100.0f;
    pthread_mutex_lock(&apps_mutex);
    add_or_update_app(name ? name : "Unknown", i->index, volume);
    printf("\n=== App List ===\n");
    for (int j = 0; j < global_apps.count; j++)
        printf("[%d] %s - %.0f%%\n", j + 1, global_apps.apps[j].name, global_apps.apps[j].volume);
    printf("\nType: <number> <volume (0-100)>\n");
    pthread_mutex_unlock(&apps_mutex);
}

void add_or_update_app(const char *name, uint32_t index, float volume) {
    for (int i = 0; i < global_apps.count; i++) {
        if (global_apps.apps[i].index == index) {
            global_apps.apps[i].volume = volume;
            return;
        }
    }
    global_apps.apps = realloc(global_apps.apps, sizeof(app_t) * (global_apps.count + 1));
    global_apps.apps[global_apps.count].name = strdup(name);
    global_apps.apps[global_apps.count].index = index;
    global_apps.apps[global_apps.count].volume = volume;
    global_apps.count++;
}

void free_apps() {
    pthread_mutex_lock(&apps_mutex);
    for (int i = 0; i < global_apps.count; i++)
        free(global_apps.apps[i].name);
    free(global_apps.apps);
    global_apps.apps = NULL;
    global_apps.count = 0;
    pthread_mutex_unlock(&apps_mutex);
}

void set_app_volume(uint32_t index, float volume_percent) {
    pa_cvolume pa_vol;
    pa_cvolume_init(&pa_vol);
    pa_cvolume_set(&pa_vol, 2, (pa_volume_t)((volume_percent / 100.0f) * PA_VOLUME_NORM));
    printf("[DEBUG] Setting app index %u volume to %.0f%%\n", index, volume_percent);
    pa_operation *op = pa_context_set_sink_input_volume(pa_ctx, index, &pa_vol, set_volume_cb, (void *)(uintptr_t)index);
    if (!op)
        fprintf(stderr, "[ERROR] Could not create operation: %s\n", pa_strerror(pa_context_errno(pa_ctx)));
    else
        pa_operation_unref(op);
}

void set_volume_cb(pa_context *c, int success, void *userdata) {
    uint32_t index = (uint32_t)(uintptr_t)userdata;
    if (success)
        printf("[DEBUG] ✅ Volume changed for app %u\n", index);
    else
        fprintf(stderr, "[ERROR] ❌ Failed to change volume for app %u: %s\n", index, pa_strerror(pa_context_errno(c)));
}