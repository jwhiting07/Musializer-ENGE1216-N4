#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <raylib.h>
#include <stdint.h>
#include <complex.h>
#include <math.h>

#define ARRAY_LEN(xs) sizeof(xs) / sizeof(xs[0])

float pi;

#define N 1024
float in[N];
float complex out[N];
float max_amp;
float smoothed[N / 2];

typedef struct
{
    float left;
    float right;
} Frame;

void fft(float in[], size_t stride, float complex out[], size_t n)
{
    assert(n > 0);

    if (n == 1)
    {
        out[0] = in[0];
        return;
    }

    fft(in, stride * 2, out, n / 2);
    fft(in + stride, stride * 2, out + n / 2, n / 2);

    for (size_t k = 0; k < n / 2; ++k)
    {
        float t = (float)k / n;
        float complex v = cexp(-2 * I * pi * t) * out[k + n / 2];
        float complex e = out[k];
        out[k] = e + v;
        out[k + n / 2] = e - v;
    }
}

float amp(float complex z)
{
    float a = fabsf(crealf(z));
    float b = fabsf(cimagf(z));
    if (a < b)
        return b;
    return a;
}

void callback(void *bufferData, unsigned int frames)
{
    // size_t limit = (frames < N) ? frames : N;

    Frame *fs = bufferData;

    memmove(in, in + frames, (N - frames) * sizeof(float));

    for (size_t i = 0; i < frames; ++i)
    {
        if ((N - frames + i) < N)
        {
            in[N - frames + i] = fs[i].left;
        }
    }

    fft(in, 1, out, N);

    max_amp = 0.0f;
    for (size_t i = 0; i < N; ++i) // N, not frames
    {
        float a = amp(out[i]);
        if (max_amp < a)
            max_amp = a;
    }
}

int main(void)
{
    pi = atan2f(1, 1) * 4;

    InitWindow(800, 600, "Musializer");
    SetTargetFPS(60);

    InitAudioDevice();
    // My girlfriend recommended I use Bruno Mars for a sample, so here we are
    Music music = LoadMusicStream("Locked Out Of Heaven.mp3");
    assert(music.stream.sampleSize == 32);
    assert(music.stream.channels == 2);
    printf("Music frame count: %u\n", music.frameCount);
    printf("Sample rate: %u\n", music.stream.sampleRate);
    printf("Sample size: %u\n", music.stream.sampleSize);
    printf("Channels: %u\n", music.stream.channels);
    PlayMusicStream(music);
    SetMusicVolume(music, 0.5f);
    AttachAudioStreamProcessor(music.stream, callback);

    while (!WindowShouldClose())
    {
        UpdateMusicStream(music);

        if (IsKeyPressed(KEY_SPACE))
        {
            if (IsMusicStreamPlaying(music))
            {
                PauseMusicStream(music);
            }
            else
            {
                ResumeMusicStream(music);
            }
        }

        int w = GetRenderWidth();
        int h = GetRenderHeight();

        BeginDrawing();
        ClearBackground(CLITERAL(Color){0x18, 0x18, 0x18, 0xFF});
        float cell_width = (float)w / (N / 2.0f);

        if (max_amp > 0.0f)
        {
            for (size_t i = 0; i < N / 2; ++i)
            {
                // map screen x logarithmically to bin index
                float t_log = (float)i / (N / 2);
                size_t bin = (size_t)(powf(N / 2, t_log)); // exponential mapping
                if (bin >= N / 2)
                    bin = N / 2 - 1;

                float gain = 2.0f; // Double the visual sensitivity
                float target = (amp(out[bin]) / max_amp) * gain;

                // Cap it at 1.0 so it doesn't go off-screen
                if (target > 1.0f)
                    target = 1.0f;

                smoothed[i] += (target - smoothed[i]) * 0.25f;

                float visualizer_height = h * 0.4f;
                float display_scale = h * 0.8f;

                DrawRectangle(
                    i * cell_width,
                    h - (display_scale * smoothed[i]),
                    cell_width,
                    display_scale * smoothed[i],
                    RED);
            }
        }
        // for (size_t i = 0; i < N; ++i)
        // {
        //     float t = amp(out[i]) / max_amp;
        //     if (t > 0)
        //     {
        //         DrawRectangle(i * cell_width, h / 2 - h / 2 * t, 1, h / 2 * t, RED);
        //     }
        //     else
        //     {
        //         DrawRectangle(i * cell_width, h / 2, 1, h / 2 * t, RED);
        //     }
        // }
        EndDrawing();
    }

    return 0;
}