#include "audio.hpp"
#ifdef GB_ALSA
#include <alsa/asoundlib.h>
#endif
Audio::~Audio() {
    done = true;
    ready.notify_all();
    if (thread.joinable())
        thread.join();
}
void Audio::start(const string &name) {
#ifdef GB_ALSA
    thread = std::thread(&Audio::run, this, name);
#else
    fprintf(stderr, "ALSA disabled (%s)\n", name.c_str());
#endif
}
void Audio::clear() {
    std::lock_guard<std::mutex> g(lock);
    head = count = 0;
}
void Audio::push(const uint8_t *data, int bytes) {
    if (!enabled)
        return;
    int gain = volume.load();
    std::lock_guard<std::mutex> g(lock);
    for (int i = 0; i + 1 < bytes; i += 2) {
        phase += 48000;
        while (phase >= 32768) {
            phase -= 32768;
            for (int ch = 0; ch < 2; ch++) {
                if (count == ring.size()) {
                    head = (head + 1) % ring.size();
                    --count;
                }
                ring[(head + count++) % ring.size()] = (int(data[i + ch]) - 128) * 256 * gain / 100;
            }
        }
    }
    ready.notify_one();
}
#ifdef GB_ALSA
void Audio::run(string name) {
    snd_pcm_t *pcm = nullptr;
    int channels = 2;
    std::vector<string> devs{name};
    if (name == "default") {
        int card = -1;
        while (snd_card_next(&card) >= 0 && card >= 0)
            devs.push_back("plughw:" + std::to_string(card) + ",0");
    }
    for (auto &device : devs) {
        for (channels = 2; channels; --channels) {
            if (snd_pcm_open(&pcm, device.c_str(), SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK) < 0) {
                pcm = nullptr;
                break;
            }
            if (!snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, channels,
                                    48000, 1, 50000))
                break;
            snd_pcm_close(pcm);
            pcm = nullptr;
        }
        if (pcm)
            break;
    }
    if (!pcm) {
        fprintf(stderr, "No PCM output, continuing silently\n");
        return;
    }
    enabled = true;
    while (!done) {
        int16_t data[512];
        {
            std::unique_lock<std::mutex> g(lock);
            ready.wait_for(g, std::chrono::milliseconds(50), [&] { return count >= 512 || done; });
            if (done || count < 512)
                continue;
            for (auto &v : data) {
                v = ring[head];
                head = (head + 1) % ring.size();
            }
            count -= 512;
        }
        if (channels == 1)
            for (int i = 0; i < 256; i++)
                data[i] = (data[i * 2] + data[i * 2 + 1]) / 2;
        for (int pos = 0; pos < 256 && !done;) {
            long n = snd_pcm_writei(pcm, data + pos * channels, 256 - pos);
            if (n > 0)
                pos += n;
            else if (n == -EAGAIN || n == 0)
                snd_pcm_wait(pcm, 15);
            else if (snd_pcm_recover(pcm, n, 1) < 0) {
                done = true;
                break;
            }
        }
    }
    enabled = false;
    snd_pcm_drop(pcm);
    snd_pcm_close(pcm);
}
#endif
