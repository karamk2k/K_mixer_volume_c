#include "k_mixer.h"
#include <stdio.h>
#include <pulse/pulseaudio.h>
#include <pthread.h>
#include <stdlib.h>

int main() {
    pa_ml = pa_mainloop_new();
    pa_ctx = pa_context_new(pa_mainloop_get_api(pa_ml), "C_Mixer");
    pa_context_set_state_callback(pa_ctx, context_state_cb, NULL);
    pa_context_connect(pa_ctx, NULL, PA_CONTEXT_NOFLAGS, NULL);

    pthread_t pulse_thread_id, input_thread_id;
    pthread_create(&pulse_thread_id, NULL, pulse_mainloop, NULL);
    pthread_create(&input_thread_id, NULL, input_handler, NULL);

    pthread_join(pulse_thread_id, NULL);
    pthread_join(input_thread_id, NULL);

    free_apps();
    pa_context_disconnect(pa_ctx);
    pa_context_unref(pa_ctx);
    pa_mainloop_free(pa_ml);
    return 0;
}
