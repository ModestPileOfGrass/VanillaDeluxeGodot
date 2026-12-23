// Unpacks the Yaz0 files of Wii U games, for check.py. Returns the bytes written, 0 for damaged data.
__declspec(dllexport) unsigned long long yaz0(const unsigned char *in, unsigned long long in_size, unsigned char *out, unsigned long long size) {
    unsigned long long at = 16, n = 0;
    while (n < size) {
        if (at >= in_size) return 0;
        unsigned flags = in[at++];
        for (int bit = 0; bit < 8 && n < size; bit++, flags <<= 1) {
            if (flags & 0x80) {
                if (at >= in_size) return 0;
                out[n++] = in[at++];
                continue;
            }
            if (at + 2 > in_size) return 0;
            unsigned a = in[at], b = in[at + 1], back = ((a & 15) << 8 | b) + 1, count = a >> 4;
            at += 2;
            if (!count) {
                if (at >= in_size) return 0;
                count = in[at++] + 16;
            }
            count += 2;
            if (back > n) return 0;
            for (; count && n < size; count--, n++) out[n] = out[n - back];
        }
    }
    return n;
}
