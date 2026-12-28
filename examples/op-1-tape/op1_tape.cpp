// op-1 tape: the tapes of the first OP-1, on the OP-1 Field.
//
//   import   In the disk mode a tape's folder takes track_1.aif to track_4.aif, as the first OP-1 gives them. The file is
//            read as it comes in: a WAV head of ours goes to the unit's own reader in place of the AIFF one, the sound
//            behind it as it is, and the cuts at the file's end (`regn`) become the track's clips.
//   export   A tape of our type shows its tracks as track_1.aif to track_4.aif, made while they are read: mono, 16 bits,
//            the cuts behind the sound, as the first OP-1 writes them.
//   type     A fifth tape type, "op-1": takes go to the tape in mono and 16 bits. In the tape's own document its
//            type stays 0, a studio tape, with a member of ours beside it: without this pack it is a studio tape.
//
// Threads: the import is the disk mode's; the type is asked from the key and display threads; op1_tape_stage is the
// audio thread's and calls nothing.
#include "build_r6e_card.h"
typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;
#define FN(type, address) ((type)(address))
#define W(p, at) (*(volatile u32*)((u32)(p) + (at)))
struct Json { u32 w[4]; };
struct FwText { u32 alloc; union { char in[16]; char* out; }; u32 length, room, more[5]; };
#define JSON_MAKE(j, kind) FN(void (*)(void*, int), 0x8c085ba8u)((j), (kind))
#define JSON_END(j) FN(void (*)(void*), 0x8c0844e0u)(j)
#define JSON_FILE(path, j) FN(int (*)(const char*, void*), 0x8c0534d0u)((path), (j))
#define JSON_WRITE(path, j) FN(int (*)(const FwText*, const void*), 0x8c053168u)((path), (j))
#define JSON_HAS(j, k) FN(int (*)(const void*, const char*), 0x8c085068u)((j), (k))
#define JSON_GET(j, k) FN(const void* (*)(const void*, const char*), 0x8c084f74u)((j), (k))
#define JSON_AT(j, k) FN(void* (*)(void*, const char*), 0x8c085e84u)((j), (k))
#define JSON_INT(j) FN(int (*)(const void*), 0x8c084840u)(j)
#define JSON_SIZE(j) FN(u32 (*)(const void*), 0x8c084c22u)(j)
#define JSON_ITEM(j, n) FN(const void* (*)(const void*, u32), 0x8c084ee0u)((j), (n))
#define JSON_SET(to, from) FN(void* (*)(void*, const void*), 0x8c0845b8u)((to), (from))
#define JSON_PUSH(a, v) FN(void* (*)(void*, const void*), 0x8c085d54u)((a), (v))
#define JSON_NUMBER(j, n) FN(void (*)(void*, int), 0x8c083b1cu)((j), (n))
#define TEXT_MAKE(out, s) FN(void (*)(FwText*, const char*), 0x8c03e434u)((out), (s))
#define FREE(p) FN(void (*)(void*), 0x8d4e63ccu)(p)
#define TAPE_DOC() FN(const void* (*)(), 0x8d4f2b80u)()
#define TAPE_NOW() FN(int (*)(), 0x8fc219a8u)()

enum { OP1_TYPE = 4, LONGEST = 15876000, MOST_CLIPS = 512, MOST_CUTS = 512, HEAD = 512 };
static const u32 TAPE_SCREEN = 0x84c9fe58u, LOOP_COLOURS = 0x84c96ae0u;
static const u32 LOOP_ON = 0xff64a722u, LOOP_OFF = 0xff24380du;
enum { TIME_LEFT = 120 };
#define MATRIX(node, m) FN(void (*)(void*, const int*), 0x8c03dbbeu)((node), (m))
static const char LOG[] = "op1f/op1_tape.cpp";
static const char KEY[] = "op1f_op1_tape", TYPE[] = "tape_type";
static volatile u32 now_op1;                            // the loaded tape is of our type: read by the audio thread

extern "C" {
int op1_tape_type() OP1F_NAMED("op1_tape_type");
int op1_tape_place_type(int) OP1F_NAMED("op1_tape_place_type");
void op1_tape_format(int, int, int) OP1F_NAMED("op1_tape_format");
void op1_tape_format_room(int, int, int) OP1F_NAMED("op1_tape_format_room");
void op1_tape_media(int) OP1F_NAMED("op1_tape_media");
void op1_tape_media_room(int) OP1F_NAMED("op1_tape_media_room");
void op1_tape_stage(void*, int*, int*) OP1F_NAMED("op1_tape_stage");
void op1_tape_stage_room(void*, int*, int*) OP1F_NAMED("op1_tape_stage_room");
void* op1_tape_find(void*, const char*) OP1F_NAMED("op1_tape_find");
int op1_tape_open(void*, u32, u32) OP1F_NAMED("op1_tape_open");
int op1_tape_write(void*, const u8*, u32) OP1F_NAMED("op1_tape_write");
int op1_tape_close(void*) OP1F_NAMED("op1_tape_close");
void op1_tape_name_of(char*, void*, const char*, int) OP1F_NAMED("op1_tape_name_of");
void op1_tape_frame(const Op1fFrame*) OP1F_NAMED("op1_tape_frame");
const char* op1_tape_pick(const char*) OP1F_NAMED("op1_tape_pick");
void op1_tape_sign(void*, int*) OP1F_NAMED("op1_tape_sign");
void op1_tape_marks(void*, void*) OP1F_NAMED("op1_tape_marks");
}

// ---- the type

static bool ours(const void* doc) { return JSON_HAS(doc, KEY) != 0 && JSON_INT(JSON_GET(doc, KEY)) == 1; }

static int type_in(const void* doc) {
    int type = JSON_INT(JSON_GET(doc, TYPE));
    return type == 0 && ours(doc) ? (int)OP1_TYPE : type;
}
extern "C" int op1_tape_type() {
    int type = type_in(TAPE_DOC());
    now_op1 = type == (int)OP1_TYPE;
    return type;
}
static void path_of(char* out, int place) {             // user/tapeNN.json
    static const char P[] = "user/tape00.json";
    for (u32 i = 0; i < sizeof(P); ++i) out[i] = P[i];
    out[10] = (char)('1' + place);                      // the unit has eight
}
static void save(const char* path, const Json* doc) {
    FwText t;
    for (u32 i = 0; i < sizeof(t) / 4u; ++i) ((volatile u32*)&t)[i] = 0;
    TEXT_MAKE(&t, path);
    if (!JSON_WRITE(&t, doc)) op1f_log(1, LOG, 1, "op-1 tape: %s could not be written", path);
    if (t.room >= 16u) FREE(t.out);
}
static void number(void* object, const char* key, int n) {
    Json v;
    JSON_NUMBER(&v, n);
    JSON_SET(JSON_AT(object, key), &v);
    JSON_END(&v);
}
extern "C" int op1_tape_place_type(int place) {
    if (place == TAPE_NOW()) return op1_tape_type();
    if ((u32)place >= 8u) return -1;
    char path[20];
    Json doc;
    int type = -1;
    path_of(path, place);
    JSON_MAKE(&doc, 0);
    if (JSON_FILE(path, &doc) && JSON_HAS(&doc, TYPE)) type = type_in(&doc);
    JSON_END(&doc);
    return type;
}
extern "C" void op1_tape_format(int place, int type, int empty) {
    op1_tape_format_room(place, type == (int)OP1_TYPE ? 0 : type, empty);
    if (type != (int)OP1_TYPE || (u32)place >= 8u) return;
    char path[20];
    Json doc;
    path_of(path, place);
    JSON_MAKE(&doc, 0);
    if (JSON_FILE(path, &doc)) { number(&doc, KEY, 1); save(path, &doc); }
    JSON_END(&doc);
}
#define BROWSER() FN(void* (*)(), 0x8fc85340u)()
#define FIND_NODE(screen, id) FN(void* (*)(void*, const char*, int), 0x8fc25cc0u)((screen), (id), 1)
static bool show(void* screen, const char* id, bool on) {
    u8* node = screen && W(screen, 4) ? (u8*)FIND_NODE(screen, id) : 0;
    if (node) *(volatile u8*)(node + 0x5c) = on;
    return node != 0;
}
extern "C" void op1_tape_media(int type) {              // the tape list's drawing: the machine of the type
    bool mine = type == (int)OP1_TYPE;
    void* screen = BROWSER();
    bool there = show(screen, "op1_device", mine);
    if (show(screen, "op1_mono", mine)) show(screen, "op1_stereo", !mine);
    op1_tape_media_room(mine && !there ? 0 : type);     // another pack's picture of the list: the studio machine
    if (mine) W(0x848da230u, 0) = OP1_TYPE;
}
static bool same(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
extern "C" const char* op1_tape_pick(const char* name) {
    if (!name) return 0;
    if (same(name, "tapebrowser.svg")) return "op1_list.svg";
    return now_op1 && same(name, "tape_4track.svg") ? "op1_tape.svg" : 0;
}

// The tape screen's signs (play, record, loop) go to the middle of the loaded tape's own sign, moved and never scaled:
// (the signs' node, nine numbers of 22.10 bits, the move in the seventh and eighth). On our picture they stand on the
// OP-1's small screen, at half their size about the same middle. The loop's sign gives way to our own, smaller and green:
// the unit has just said whether its own shows (+0x84), and says it anew at every frame.
static void loop_sign(void* screen) {
    u8* theirs = (u8*)W(TAPE_SCREEN, 0x84);
    if (theirs && show(screen, "op1_loop", *(volatile u8*)(theirs + 0x5c) != 0)) *(volatile u8*)(theirs + 0x5c) = 0;
}
// The style's screen while it holds our picture, or 0.
static void* our_screen() {
    if (!now_op1) return 0;
    u32 style = W(TAPE_SCREEN, 0xf0);
    void* screen = style && W(style, 0) == 0x848da998u ? (void*)W(style, 0x160) : 0;
    return screen && W(screen, 4) && FIND_NODE(screen, "op1_body") ? screen : 0;
}
// The time stands left of the speed's needle, which has the middle. The digits are the tape screen's own, for every type
// of tape: put back as they were when another picture shows.
static void place_time(bool ours) {
    static bool moved;
    if (!ours && !moved) return;
    void* node = W(TAPE_SCREEN, 4) ? FIND_NODE((void*)TAPE_SCREEN, "timecode") : 0;
    if (!node) return;
    int m[9];
    for (u32 i = 0; i < 9u; ++i) m[i] = ((volatile int*)((u8*)node + 4))[i];
    if (moved != ours) {
        m[6] += ours ? -(TIME_LEFT << 10) : TIME_LEFT << 10;
        MATRIX(node, m);
        moved = ours;
    }
}
extern "C" void op1_tape_sign(void* node, int* m) {
    void* screen = our_screen();
    bool first = node == (void*)W(0x84c9ff94u, 0);
    if (first) place_time(screen != 0);
    if (screen) {
        if (first) loop_sign(screen);
        u32 middle = node == (void*)W(0x84c9ffa0u, 0) ? 0x84c9ffa4u : 0x84c9ff98u;       // fast forward has its own
        m[6] += (int)W(middle, 0) >> 1;
        m[7] += (int)W(middle, 4) >> 1;
        m[0] >>= 1;
        m[4] >>= 1;
    }
    MATRIX(node, m);
}
// The loop's ends and line take two of the unit's colours, for the loop on and off, at every draw: ours while they do.
extern "C" void op1_tape_marks(void* tape, void* time) {
    bool ours = our_screen() != 0;
    u32 on = W(LOOP_COLOURS, 0), off = W(LOOP_COLOURS, 4);
    if (ours) { W(LOOP_COLOURS, 0) = LOOP_ON; W(LOOP_COLOURS, 4) = LOOP_OFF; }
    FN(void (*)(void*, void*), 0x8fc82cc0u)(tape, time);
    if (ours) { W(LOOP_COLOURS, 0) = on; W(LOOP_COLOURS, 4) = off; }
}

// The bus on its way to the tape, 64 frames a side: mono, 16 bits.
extern "C" void op1_tape_stage(void* object, int* left, int* right) {
    if (!now_op1) { op1_tape_stage_room(object, left, right); return; }
    for (u32 i = 0; i < 64u; ++i) {
        int m = (left[i] >> 1) + (right[i] >> 1);
        m = m > 0x7fff7fff ? 0x7fff0000 : (int)(((u32)m + 0x8000u) & 0xffff0000u);
        left[i] = m;
        right[i] = m;
    }
}

// ---- the import

enum { WAITING, PLAIN, SOUND, TAIL };                   // the head, a file that is not ours, the sound, what is behind it
static struct {
    void* owner;
    u32 stock_step;                                     // the unit's own step behind an import, while ours stands there
    u32 step, held;                                     // the head's bytes held in `head`
    u32 left;                                           // bytes of the sound still to come
    u32 swap, odd;                                      // the sound is big-endian; a byte waits for its other half
    u8 odd_byte;
    u32 got, size, skip;                                // the tail: a chunk's head or a cut, gathered in `piece`
    u32 in_cuts, cuts;
    u8 piece[88];
    u8 head[HEAD];
    int from[MOST_CUTS], to[MOST_CUTS];
} in;
static u8 turned[2048];

#define STOCK_OPEN FN(int (*)(void*, u32, u32), 0x8fcad7f8u)
#define STOCK_WRITE FN(int (*)(void*, const u8*, u32), 0x8fcae0bcu)
#define STOCK_CLOSE FN(int (*)(void*), 0x8fcadc0cu)
#define STOCK_FIND FN(void* (*)(void*, const char*), 0x8fcbbaccu)

static u32 be(const u8* p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static bool tag(const u8* p, const char* t) { return p[0] == (u8)t[0] && p[1] == (u8)t[1] && p[2] == (u8)t[2] && p[3] == (u8)t[3]; }
static void le(u8* p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

static void as_aiff(void* o);
extern "C" void* op1_tape_find(void* folder, const char* name) {
    void* found = STOCK_FIND(folder, name);
    if (found || !name) return found;
    static const char A[] = "track_";
    char wav[] = "track_1.wav";
    for (u32 i = 0; i < 6u; ++i) if ((name[i] | 0x20) != (A[i] | 0x20)) return 0;
    if (name[6] < '1' || name[6] > '4' || name[7] != '.') return 0;
    const char* e = name + 8;
    if ((e[0] | 0x20) != 'a' || (e[1] | 0x20) != 'i' || (e[2] | 0x20) != 'f') return 0;
    if (e[3] && (((e[3] | 0x20) != 'f' && (e[3] | 0x20) != 'c') || e[4])) return 0;
    wav[6] = name[6];
    found = STOCK_FIND(folder, wav);
    if (found) as_aiff(found);
    return found;
}

static void sort_cuts() {
    u32 n = 0;
    for (u32 i = 0; i < in.cuts; ++i) {
        int a = in.from[i], b = in.to[i];
        if (a < 0) a = 0;
        if (b > (int)LONGEST) b = LONGEST;
        if (b <= a) continue;
        u32 at = n++;
        for (; at > 0u && in.from[at - 1u] > a; --at) { in.from[at] = in.from[at - 1u]; in.to[at] = in.to[at - 1u]; }
        in.from[at] = a;
        in.to[at] = b;
    }
    u32 kept = 0;                                       // no clip over another
    for (u32 i = 0; i < n; ++i) {
        int a = in.from[i];
        if (kept && a < in.to[kept - 1u]) a = in.to[kept - 1u];
        if (in.to[i] <= a) continue;
        in.from[kept] = a;
        in.to[kept++] = in.to[i];
    }
    in.cuts = kept;
}
static void join_cuts(u32 most) {                       // more than the unit holds: the closest become one
    while (in.cuts > most && in.cuts > 1u) {
        u32 at = 1;
        for (u32 i = 2; i < in.cuts; ++i) if (in.from[i] - in.to[i - 1u] < in.from[at] - in.to[at - 1u]) at = i;
        in.to[at - 1u] = in.to[at];
        --in.cuts;
        for (u32 i = at; i < in.cuts; ++i) { in.from[i] = in.from[i + 1u]; in.to[i] = in.to[i + 1u]; }
    }
}

// In place of the unit's own step behind an import, for a file of the first OP-1: (tape, track, frames).
static void landed(int tape, int track, int frames) {
    char path[20];
    Json doc, clips;
    if ((u32)tape >= 8u) return;
    path_of(path, tape);
    if (in.cuts == 0u && frames > 0) { in.from[0] = 0; in.to[0] = frames; in.cuts = 1; }
    sort_cuts();
    JSON_MAKE(&doc, 0);
    if (!JSON_FILE(path, &doc)) { op1f_log(1, LOG, 2, "op-1 tape: %s could not be read", path); JSON_END(&doc); return; }
    JSON_MAKE(&clips, 6);
    int id = -1;
    u32 kept = 0;
    if (JSON_HAS(&doc, "clips")) {
        const void* old = JSON_GET(&doc, "clips");
        u32 n = JSON_SIZE(old);
        for (u32 i = 0; i < n; ++i) {
            const void* c = JSON_ITEM(old, i);
            int its = JSON_INT(JSON_GET(c, "id"));
            if (JSON_INT(JSON_GET(c, "ch")) == track) continue;
            if (its > id) id = its;
            JSON_PUSH(&clips, c);
            ++kept;
        }
    }
    if (kept == 0u) number(&doc, KEY, 1);               // the tape held nothing else: it becomes one of ours
    join_cuts(kept + 1u < (u32)MOST_CLIPS ? (u32)MOST_CLIPS - kept : 1u);
    for (u32 i = 0; i < in.cuts; ++i) {
        Json clip, pad, none;
        JSON_MAKE(&clip, 0);
        number(&clip, "id", ++id);
        number(&clip, "ch", track);
        number(&clip, "start", in.from[i]);
        number(&clip, "stop", in.to[i]);
        JSON_MAKE(&pad, 6);
        JSON_NUMBER(&none, -1);
        for (u32 k = 0; k < 4u; ++k) JSON_PUSH(&pad, &none);
        JSON_SET(JSON_AT(&clip, "padding"), &pad);
        JSON_PUSH(&clips, &clip);
        JSON_END(&none);
        JSON_END(&pad);
        JSON_END(&clip);
    }
    JSON_SET(JSON_AT(&doc, "clips"), &clips);
    save(path, &doc);
    op1f_log(3, LOG, 3, "op-1 tape: track %d of tape %d: %d frames, %u clips", track + 1, tape + 1, frames, in.cuts);
    JSON_END(&clips);
    JSON_END(&doc);
}

// The head read as far as it is held. 0: more is needed; 1: ours, `sound` where the sound begins; 2: not ours.
static int read_head(u32* sound, u32* channels) {
    const u8* h = in.head;
    if (in.held < 12u) return 0;
    if (!tag(h, "FORM") || !(tag(h + 8, "AIFC") || tag(h + 8, "AIFF"))) return 2;
    bool good = false, aifc = tag(h + 8, "AIFC");
    u32 at = 12;
    for (;;) {
        if (at + 8u > (u32)HEAD) return 2;
        if (at + 8u > in.held) return 0;
        u32 size = be(h + at + 4);
        if (tag(h + at, "SSND")) {
            if (!good || size < 8u || at + 16u > (u32)HEAD) return 2;
            if (at + 16u > in.held) return 0;
            u32 offset = be(h + at + 8);
            if (offset != 0u) return 2;
            in.left = size - 8u;
            in.skip = size & 1u;
            *sound = at + 16u;
            return 1;
        }
        if (size > (u32)HEAD) return 2;
        if (at + 8u + size > in.held) return in.held >= (u32)HEAD ? 2 : 0;
        if (tag(h + at, "COMM")) {
            const u8* c = h + at + 8;
            if (size < (aifc ? 22u : 18u)) return 2;
            *channels = (u32)c[0] << 8 | c[1];
            // 16 bits, 44,100 a second (0x400e ac44, a float of ten bytes)
            if (*channels - 1u > 1u || c[6] || c[7] != 16 || c[8] != 0x40 || c[9] != 0x0e || c[10] != 0xac || c[11] != 0x44) return 2;
            in.swap = !(aifc && tag(c + 18, "sowt"));
            if (in.swap && aifc && !tag(c + 18, "NONE") && !tag(c + 18, "twos")) return 2;
            good = true;
        }
        at += 8u + ((size + 1u) & ~1u);
    }
}

static int sound(void* o, const u8* data, u32 bytes) {
    if (!in.swap) return bytes ? STOCK_WRITE(o, data, bytes) : 0;
    while (bytes) {
        u32 n = 0;
        while (bytes && n + 2u <= sizeof(turned)) {
            u8 b = *data++;
            --bytes;
            if (!in.odd) { in.odd = 1; in.odd_byte = b; continue; }
            turned[n] = b;
            turned[n + 1u] = in.odd_byte;
            n += 2u;
            in.odd = 0;
        }
        if (n && STOCK_WRITE(o, turned, n) < 0) return -1;
    }
    return 0;
}

static void tail(const u8* data, u32 bytes) {           // the chunks behind the sound: `regn` holds a count, then 88 bytes a cut
    while (bytes) {
        if (in.skip) { u32 n = in.skip < bytes ? in.skip : bytes; in.skip -= n; data += n; bytes -= n; continue; }
        u32 want = in.in_cuts == 0u ? 8u : in.in_cuts == 1u ? 4u : 88u;
        in.piece[in.got++] = *data++;
        --bytes;
        if (in.got < want) continue;
        in.got = 0;
        if (want == 8u) {
            in.size = be(in.piece + 4);
            if (tag(in.piece, "regn") && in.size >= 4u) in.in_cuts = 1;
            else in.skip = (in.size + 1u) & ~1u;
            continue;
        }
        if (want == 88u && in.cuts < (u32)MOST_CUTS) {
            in.from[in.cuts] = (int)be(in.piece + 20);
            in.to[in.cuts] = (int)be(in.piece + 28);
            ++in.cuts;
        }
        in.size -= want;
        in.in_cuts = 2;
        if (in.size < 88u) { in.skip = in.size + (in.size & 1u); in.in_cuts = 0; }
    }
}

static int take(void* o, const u8* data, u32 bytes) {
    if (in.step == (u32)SOUND) {
        u32 n = bytes < in.left ? bytes : in.left;
        if (n && sound(o, data, n) < 0) return -1;
        in.left -= n;
        data += n;
        bytes -= n;
        if (in.left == 0u) in.step = TAIL;
    }
    if (in.step == (u32)TAIL) tail(data, bytes);
    return 0;
}

// ---- the export
//
// A track shown as an AIFF is the unit's own track object with a table of functions of ours: its size and its read are
// ours, the rest is stock's. The read takes the unit's WAV from stock's read (32 bits, both sides) and gives the first
// OP-1's file: a head of 112 bytes, 15,892,480 samples (what the Field does not have is silence), the cuts.

enum { AIFF_HEAD = 112, AIFF_FRAMES = 15892480, AIFF_SOUND = AIFF_FRAMES * 2, WAV_HEAD = 44, FRAMES = 256 };
#define TRACK_TABLE 0x8490fb2cu                         // the track object's functions: 3 the read, 9 the size
#define STOCK_READ FN(int (*)(void*, u8*, u32), 0x8fcae658u)
static u32 table[2 + 12];
static struct {
    void* owner;
    u32 at, cuts, ended;                                // the place in the file; stock has no more
    u32 held, used;                                     // samples made and not given yet
    int raw[2 * FRAMES];
    u16 made[FRAMES];
    int from[MOST_CUTS], to[MOST_CUTS];
} out;

static u32 cuts_of(int tape, int track, int* from, int* to) {
    char path[20];
    Json doc;
    u32 cuts = 0;
    if ((u32)tape >= 8u) return 0;
    path_of(path, tape);
    JSON_MAKE(&doc, 0);
    if (JSON_FILE(path, &doc) && JSON_HAS(&doc, "clips")) {
        const void* clips = JSON_GET(&doc, "clips");
        u32 n = JSON_SIZE(clips);
        for (u32 i = 0; i < n && cuts < (u32)MOST_CUTS; ++i) {
            const void* c = JSON_ITEM(clips, i);
            if (JSON_INT(JSON_GET(c, "ch")) != track) continue;
            if (from) { from[cuts] = JSON_INT(JSON_GET(c, "start")); to[cuts] = JSON_INT(JSON_GET(c, "stop")); }
            ++cuts;
        }
    }
    JSON_END(&doc);
    return cuts;
}
static u32 aiff_size(u32 cuts) { return (u32)AIFF_HEAD + (u32)AIFF_SOUND + 12u + 88u * cuts; }
static unsigned long long size_of(void* o) {            // asked again for every piece while a track is read
    return aiff_size(o == out.owner ? out.cuts : cuts_of((int)W(o, 0x80), (int)W(o, 0x7c), 0, 0));
}

static void give(void* o) {                             // a track opened to be read
    if (W(o, 0) != (u32)&table[2]) return;
    out.owner = o;
    out.at = out.ended = out.held = out.used = 0;
    out.cuts = cuts_of((int)W(o, 0x80), (int)W(o, 0x7c), out.from, out.to);
    u8 head[WAV_HEAD];
    if (STOCK_READ(o, head, WAV_HEAD) != (int)WAV_HEAD) out.ended = 1;
}
static u8 byte_of(u32 v, u32 at) { return (u8)(v >> (24u - 8u * at)); }
static u8 head_byte(u32 at) {
    static const u8 HEAD_OF[AIFF_HEAD] = {
        'F','O','R','M', 0,0,0,0, 'A','I','F','C', 'F','V','E','R', 0,0,0,4, 0xa2,0x80,0x51,0x40,
        'C','O','M','M', 0,0,0,64, 0,1, 0,0xf2,0x80,0, 0,16, 0x40,0x0e,0xac,0x44,0,0,0,0,0,0, 's','o','w','t',
        41, 'S','i','g','n','e','d',' ','i','n','t','e','g','e','r',' ','(','l','i','t','t','l','e','-','e','n','d','i','a','n',')',
        ' ','l','i','n','e','a','r',' ','P','C','M', 'S','S','N','D', 0x01,0xe5,0x00,0x08, 0,0,0,0, 0,0,0,0 };
    return at - 4u < 4u ? byte_of(aiff_size(out.cuts) - 8u, at - 4u) : HEAD_OF[at];
}
static u8 tail_byte(u32 at) {                           // `regn`, its size, the count, then 88 bytes a cut: all 0 but two
    static const u8 REGN[4] = { 'r','e','g','n' };
    if (at < 4u) return REGN[at];
    if (at < 8u) return byte_of(4u + 88u * out.cuts, at - 4u);
    if (at < 12u) return byte_of(out.cuts, at - 8u);
    at -= 12u;
    u32 cut = 0;
    while (at >= 88u) { at -= 88u; ++cut; }
    if (cut >= out.cuts) return 0;
    if (at - 20u < 4u) return byte_of((u32)out.from[cut], at - 20u);
    if (at - 28u < 4u) return byte_of((u32)out.to[cut], at - 28u);
    return 0;
}
static bool more_sound(void* o) {
    int got = out.ended ? 0 : STOCK_READ(o, (u8*)out.raw, sizeof(out.raw));
    if (got < 0) return false;
    u32 n = (u32)got >> 3;
    if (n < (u32)FRAMES) out.ended = 1;
    for (u32 i = 0; i < (u32)FRAMES; ++i) {
        int m = i < n ? (out.raw[2u * i] >> 1) + (out.raw[2u * i + 1u] >> 1) : 0;
        out.made[i] = m > 0x7fff7fff ? 0x7fffu : (u16)(((u32)m + 0x8000u) >> 16);
    }
    out.held = FRAMES;
    out.used = 0;
    return true;
}
static int read_aiff(void* o, u8* to, u32 bytes) {
    if (o != out.owner) return -1;
    const u32 behind = (u32)AIFF_HEAD + (u32)AIFF_SOUND, end = aiff_size(out.cuts);
    u32 done = 0;
    while (done < bytes && out.at < end) {
        if (out.at < (u32)AIFF_HEAD) to[done] = head_byte(out.at);
        else if (out.at >= behind) to[done] = tail_byte(out.at - behind);
        else {
            if (out.used == out.held && !more_sound(o)) return done ? (int)done : -1;
            u16 v = out.made[out.used];
            if (out.at & 1u) { to[done] = (u8)(v >> 8); ++out.used; }    // the head's length is even
            else to[done] = (u8)v;
        }
        ++done;
        ++out.at;
    }
    return (int)done;
}
static void as_aiff(void* o) {
    if (W(o, 0) != TRACK_TABLE) return;                 // not the unit's own track object
    for (u32 i = 0; i < 14u; ++i) ((volatile u32*)table)[i] = W(TRACK_TABLE - 8u, 4u * i);
    table[2 + 3] = (u32)(void*)read_aiff;
    table[2 + 9] = (u32)(void*)size_of;
    W(o, 0) = (u32)&table[2];
}
// In a tape's folder of the disk mode: a track's name. The folder's behaviour names the tape.
extern "C" void op1_tape_name_of(char* name, void* folder, const char*, int track) {
    static const char T[] = "track_1.wav";
    for (u32 i = 0; i < sizeof(T); ++i) name[i] = T[i];
    name[6] = (char)('0' + track);
    void* behaviour = folder ? (void*)W(folder, 0x24) : 0;
    if (track > 4 || !behaviour) return;
    int place = FN(int (*)(void*), 0x8fcbaebcu)(behaviour);
    if ((u32)place < 8u && op1_tape_place_type(place) == (int)OP1_TYPE) { name[8] = 'a'; name[9] = 'i'; name[10] = 'f'; }
}

extern "C" int op1_tape_open(void* o, u32 a, u32 b) {
    in.owner = o;
    in.step = WAITING;
    in.held = in.left = in.swap = in.odd = in.got = in.size = in.skip = in.in_cuts = in.cuts = in.stock_step = 0;
    int r = STOCK_OPEN(o, a, b);
    if (r && a == 0u) give(o);
    return r;
}
extern "C" int op1_tape_write(void* o, const u8* data, u32 bytes) {
    if (o != in.owner || in.step == (u32)PLAIN) return STOCK_WRITE(o, data, bytes);
    if (in.step != (u32)WAITING) return take(o, data, bytes) < 0 ? -1 : (int)bytes;
    u32 used = 0, at = 0, channels = 1;
    while (used < bytes && in.held < (u32)HEAD) in.head[in.held++] = data[used++];
    int what = read_head(&at, &channels);
    if (what == 0 && in.held < (u32)HEAD) return (int)bytes;
    if (what != 1) {
        in.step = PLAIN;
        if (STOCK_WRITE(o, in.head, in.held) < 0) return -1;
        return used < bytes && STOCK_WRITE(o, data + used, bytes - used) < 0 ? -1 : (int)bytes;
    }
    static const u8 WAV[44] = { 'R','I','F','F', 0,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0, 1,0, 1,0,
                                0x44,0xac,0,0, 0,0,0,0, 2,0, 16,0, 'd','a','t','a', 0,0,0,0 };
    u8 wav[44];
    for (u32 i = 0; i < 44u; ++i) wav[i] = WAV[i];
    le(wav + 4, in.left + 36u);
    wav[22] = (u8)channels;
    le(wav + 28, channels == 2u ? 176400u : 88200u);
    wav[32] = (u8)(channels * 2u);
    le(wav + 40, in.left);
    in.step = SOUND;
    if (STOCK_WRITE(o, wav, 44) < 0) return -1;
    if (W(o, 0x8c)) { in.stock_step = W(o, 0x8c); W(o, 0x8c) = (u32)(void*)landed; }
    if (take(o, in.head + at, in.held - at) < 0) return -1;
    return take(o, data + used, bytes - used) < 0 ? -1 : (int)bytes;
}
extern "C" int op1_tape_close(void* o) {
    if (o == in.owner && in.step == (u32)WAITING && in.held) STOCK_WRITE(o, in.head, in.held);
    int r = STOCK_CLOSE(o);
    if (o == in.owner && in.stock_step) {               // the import is over: a later close of this object is not one
        W(o, 0x8c) = in.stock_step;
        W(o, 0x28) = 0xffffffffu;                       // the frames to come: as before the import
        in.stock_step = 0;
    }
    if (o == in.owner) in.owner = 0;
    if (o == out.owner) out.owner = 0;
    return r;
}

extern "C" void op1_tape_frame(const Op1fFrame*) {}
