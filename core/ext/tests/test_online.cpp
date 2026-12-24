// Two copies of this program play Mario vs. Luigi against each other through the real core program and the real network code,
// as two displays would, without the engine. Buttons come from key files by exact step. Every drawn frame writes how the partner
// is drawn (partner_view.h), so that the picture at a bad connection can be judged.
//
//   test_online CORE.exe ROM PLACE PORT OTHERPORT KEYS MATCH LOG [seconds] [frames per second] [delay jitter loss]
// KEYS as for coop_test (only this player's). MATCH: lines "pad1 pad2" (hex) per step, from the start of the level.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "../link_os.h"
#include "../link_show.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

struct Key { int kind, nth, from, to; uint32_t pad; };
static std::vector<Key> keys;
static std::vector<uint32_t> match;

static int number_after(const char *text, const char *name) {
    const char *p = strstr(text, name);
    return p ? atoi(p + strlen(name)) : -1;
}
static bool net(const char *line) {
    int result = -1;
    const bool ok = link_net(line, &result) && result == 0;
    if (!ok) printf("%s: failed (%d) %s\n", line, result, link_net_status());
    return ok;
}

int main(int argc, char **argv) {
    if (argc < 9) return printf("see the head of the file\n"), 1;
    setvbuf(stdout, nullptr, _IONBF, 0);
    const int place = atoi(argv[3]);
    const double seconds = argc > 9 ? atof(argv[9]) : 60, fps = argc > 10 ? atof(argv[10]) : 144;
    std::vector<uint8_t> rom;
    if (FILE *f = fopen(argv[2], "rb")) {
        fseek(f, 0, SEEK_END);
        rom.resize((size_t) ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(rom.data(), 1, rom.size(), f) != rom.size()) rom.clear();
        fclose(f);
    }
    if (FILE *f = fopen(argv[6], "r")) {
        static const char *names[] = {"A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L", "X", "Y"};
        char line[256], word[100];
        while (fgets(line, sizeof line, f)) {
            Key k = {-1, 0, 0, 0, 0};
            char *at = line;
            if (*at == '@') k.kind = strtol(at + 1, &at, 10);
            if (*at == '#' && at != line) k.nth = strtol(at + 1, &at, 10);
            if (line[0] == '#' || sscanf(at, "%d %d %99s", &k.from, &k.to, word) != 3) continue;
            for (char *w = strtok(word, "+"); w; w = strtok(nullptr, "+"))
                for (int b = 0; b < 12; b++)
                    if (!strcmp(names[b], w)) k.pad |= 1u << b;
            keys.push_back(k);
        }
        fclose(f);
    }
    if (FILE *f = fopen(argv[7], "r")) {
        unsigned a, b;
        while (fscanf(f, "%x %x", &a, &b) == 2) match.push_back(place ? b : a);
        fclose(f);
    }
    FILE *log = fopen(argv[8], "w");
    if (rom.empty() || keys.empty() || match.empty() || !log) return printf("a file is missing\n"), 1;
    wchar_t program[1024], text[1024];
    MultiByteToWideChar(CP_ACP, 0, argv[1], -1, program, 1024);
    swprintf(text, 1024, L"%hs.core.txt", argv[8]);
    static const LinkWish wish = {LINK_LIST_3D, 0, true};
    if (!link_start(program, text, rom.data(), rom.size(), nullptr, 0, true)) return printf("not started: %s\n", link_error()), 1;
    char line[200];
    snprintf(line, sizeof line, "open %s", argv[4]);
    if (!net(line)) return 1;
    if (argc > 13) {
        snprintf(line, sizeof line, "simulate %s %s %s", argv[11], argv[12], argv[13]);
        net(line);
    }
    snprintf(line, sizeof line, "room %064d %d", 7, place);
    if (!net(line)) return 1;
    snprintf(line, sizeof line, "peer %d 127.0.0.1:%s", 1 - place, argv[5]);
    if (!net(line)) return 1;
    if (place == 0) net("settings {\"mode\":\"versus\"}");
    Sleep(1500);
    if (!net("begin 2") || !link_run(LINK_RUN_ON, 2, &wish)) return printf("cannot begin: %s\n", link_error()), 1;

    const int64_t rate = link_clock_rate(), start = link_now();
    net("display 1");
    int kind = -1, began = 0, level = -1, count[400] = {}, frames = 0, models = 0, with_partner = 0;
    double worst = 0;
    int64_t last = start;
    for (int64_t next = start; link_now() - start < (int64_t) (seconds * (double) rate); next += (int64_t) ((double) rate / fps)) {
        while (link_now() < next) Sleep(1);
        const int64_t now = link_now();
        LinkMoment m;
        if (!link_moment(now, &m)) {
            if (!link_running()) return printf("ended: %s\n", link_error()), 1;
            continue;
        }
        static int64_t say;
        if (now > say) say = now + 10 * rate, printf("[%d] step %u of the picture, own player %u, %s\n", place, m.frame->ahead.step, m.frame->own_player, strstr(m.frame->state, "\"kind\""));
        const int step = number_after(m.frame->state, "\"frame\":"), scene = number_after(m.frame->state, "\"kind\":");
        if (scene != kind) {
            kind = scene, began = step;
            if (scene >= 0 && scene < 400) count[scene]++;
            printf("[%d] scene %d at step %d\n", place, scene, step);
            if (scene == 3 && level < 0) level = step;
        }
        // The next press belongs to a step that is a few steps later than the picture. Files count from the scene's start.
        uint32_t pad = 0;
        if (kind == 3 && level >= 0 && step - level < (int) match.size()) pad = step > level ? match[(size_t) (step - level)] : 0;
        else if (kind != 3)
            for (const Key &k : keys)
                if (k.kind == kind && (!k.nth || k.nth == count[kind]) && step - began >= k.from && step - began <= k.to + 1) pad |= k.pad;
        const uint32_t pads[4] = {pad, 0, 0, 0};
        {
            static const int16_t none[4][2] = {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}};
            link_input(pads, none, now);
        }
        const ViewActor *v;
        const double t = (double) link_now();
        const int n = link_partner((double) (now - last) * 1000 / (double) rate, &v);
        worst = fmax(worst, ((double) link_now() - t) * 1e6 / (double) rate);
        last = now;
        frames++;
        for (int i = 0; i < n; i++) {
            if (!v[i].to->slot) continue;
            const bool own = v[i].flags & VIEW_OWN;
            if (!own) {
                with_partner++;
                static LinkPast past;
                models += link_partner_models((uint32_t) v[i].step, &past);
            }
            fprintf(log, "%.3f %d %d %.3f %.3f %.3f %.3f %.3f %.3f %u %d\n", (double) (now - start) * 1000 / (double) rate, own ? 0 : 1, (int) v[i].flags, (double) (m.frame->ahead.step - 2) + m.share, v[i].step,
                    v[i].x / 4096, v[i].y / 4096, (v[i].x - v[i].here[0]) / 4096, (v[i].y - v[i].here[1]) / 4096, m.frame->final_step, v[i].to->animation);
        }
    }
    printf("[%d] %d frames, the partner in %d of them, his models there in %d, looking takes at most %.0f us\n", place, frames, with_partner, models, worst);
    printf("[%d] %.900s\n", place, link_net_status());
    net("leave");
    fclose(log);
    link_stop();
    return with_partner ? 0 : 1;
}
