#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// #include "sdefl/sinfl.c"
// #include "sdefl/sdefl.c"

#include "miniz/miniz.c"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned long long int u64;
typedef signed int s32;
typedef unsigned char b8;

#define U16_MAX 0xffff
#define U32_MAX 0xffffffff
#define U64_MAX 0xffffffffffffffff

#define todo() do{ fprintf(stderr, "%s:%d:TODO\n", __FILE__, __LINE__); exit(1); }while(0)

#define da_reserve(xs, len) do{\
    u64 __FILE__##__LINE__##cap = (xs)->cap;\
    if(__FILE__##__LINE__##cap == 0) __FILE__##__LINE__##cap = 256;\
    while(__FILE__##__LINE__##cap < (len)) __FILE__##__LINE__##cap <<= 1;\
    if(__FILE__##__LINE__##cap != (xs)->cap) {\
        (xs)->cap = __FILE__##__LINE__##cap;\
        (xs)->data = realloc((xs)->data, (xs)->cap * sizeof(*(xs)->data));\
        if(!(xs)->data) todo();\
    }\
}while(0)

#define da_append(xs, x) do{\
    da_reserve((xs), (xs)->len + 1);\
    (xs)->data[(xs)->len++] = (x);\
}while(0)

typedef struct {
    u8 *data;
    u64 len;
} str;

#define str_fmt "%.*s"
#define str_arg(s) (s32) (s).len, (s).data

typedef struct {
    u8 *data;
    u64 len;
    u64 cap;
} str_builder;

typedef struct {
    u8 *data;
    u64 len;

    u64 off;
    u8 i;
} Mem;

#define Mem_fmt "{ data: %p, len: %llu, off: %llu, i: %u}"
#define Mem_arg(m) (void *) (m).data, (m).len, (m).off, (m).i

#define mem_from(d, l) { (d), (l), (0), (0) }
#define mem_fromd(d) { (d), (sizeof(d)), (0), (0) }

#define mem_read_u8(m, b) mem_read_u8_impl(__FILE__, __LINE__, (m), (b))
u8 mem_read_u8_impl(char *file, s32 line, Mem *mem, u8 bits) {
    if(8 < bits) {
        fprintf(stderr, "%s:%d:mem_read_u8("Mem_fmt", %u)\n", file, line, Mem_arg(*mem), bits);
        todo();
    }

    u8 n = 0;
    for(u8 i=0;i<bits;i++) {
        if(mem->len <= mem->off) {
            fprintf(stderr, "%s:%d:mem_read_u8("Mem_fmt", %u)\n", file, line, Mem_arg(*mem), bits);
            todo();
        }
        if(8 <= mem->i) todo();

        n |= ((mem->data[mem->off] & (1 << mem->i)) >> mem->i) << i;

        mem->i += 1;
        if(mem->i == 8) {
            mem->off += 1;
            mem->i = 0;
        }
    }

    return n;
}

u16 mem_read_u16(Mem *mem, u8 bits) {
    if(16 < bits) todo();

    u16 n = 0;
    for(u8 i=0;i<bits;i++) {
        if(mem->len <= mem->off) todo();
        if(8 <= mem->i) todo();

        n |= ((mem->data[mem->off] & (1 << mem->i)) >> mem->i) << i;

        mem->i += 1;
        if(mem->i == 8) {
            mem->off += 1;
            mem->i = 0;
        }
    }

    return n;
}

u32 mem_read_u32(Mem *mem, u8 bits) {
    if(32 < bits) todo();

    u32 n = 0;
    for(u8 i=0;i<bits;i++) {
        if(mem->len <= mem->off) todo();
        if(8 <= mem->i) todo();

        n |= ((mem->data[mem->off] & (1 << mem->i)) >> mem->i) << i;

        mem->i += 1;
        if(mem->i == 8) {
            mem->off += 1;
            mem->i = 0;
        }
    }

    return n;
}

u8 mem_read_u8_rev(Mem *mem, u8 bits) {
    if(8 < bits) todo();

    u8 n = 0;
    for(u8 i=0;i<bits;i++) {
        if(mem->len <= mem->off) todo();
        if(8 <= mem->i) todo();

        n <<= 1;
        n |= ((mem->data[mem->off] & (1 << mem->i)) >> mem->i);

        mem->i += 1;
        if(mem->i == 8) {
            mem->off += 1;
            mem->i = 0;
        }
    }

    return n;
}

b8 mem_eof(Mem *mem) {

    return mem->len <= mem->off;

    // return mem->off < mem->len && mem->i != 0;
}

typedef struct {
    u8 *data;
    u64 len;
    u64 cap;

    u8 i;
} Sink;

#define sink_fmt "{ data: %p, len: %llu, cap: %llu, i: %u }"
#define sink_arg(s) (void *) (s).data, (s).len, (s).cap, (s).i

void sink_print(Sink *s) {
    if(s->len == 0) {
        printf("0b (0)\n");
        return;
    }

    printf("0b");
    for(u64 i=0;i<s->len - 1;i++) {
        u8 b = s->data[i];
        if(i != 0) {
            printf("_");
        }
        for(u64 j=0;j<8;j++) {
            printf("%u", !!(b & (1 << j)));
        }
    }

    if(1 < s->len && 0 < s->i) {
        printf("_");
    }
    u8 b = s->data[s->len - 1];
    for(u64 i=0;i<s->i;i++) {
        printf("%u", !!(b & (1 << i)));
    }

    printf(" (%llu * 8 + %u = %llu)\n", s->len - 1, s->i, (s->len - 1) * 8 + s->i);
}

void sink_push(Sink *s, u8 bit) {
    if(1 < bit) todo();
    if(7 < s->i) todo();

    if(s->i == 0) {
        da_append(s, 0);
    }

    s->data[s->len - 1] |= (u8) (bit << s->i);

    s->i += 1;
    if(s->i == 8) {
        s->i = 0;
    }

}

void sink_push_bits(Sink *s, u16 b, u8 bits) {
    if(16 < bits) todo();

    for(u16 j=0;j<bits;j++) {
        u8 bit = !!(b & (u16) (1 << j));
        sink_push(s, bit);
    }
}

void sink_push_u8s(Sink *s, u8 *bs, u64 len) {
    for(u64 i=0;i<len;i++) {
        u8 b = bs[i];
        for(u64 j=0;j<8;j++) {
            sink_push(s, !!(b & (1<< j)));
        }
    }
}

u64 sink_reserve(Sink *s, u64 n) {
    if(s->i != 0) todo();

    da_reserve(s, s->len + n);
    u64 off = s->len;
    s->len += n;

    // TODO: maybe zero initialize ?

    return off;
}

void sink_push_u8(Sink *s, u8 n) {
    sink_push_u8s(s, &n, 1);
}

void sink_push_u16(Sink *s, u16 n) {
    sink_push_u8s(s, (u8 *) &n, 2);
}

void sink_push_u32(Sink *s, u32 n) {
    sink_push_u8s(s, (u8 *) &n, 4);
}

void sink_byte_align(Sink *s) {

    while(s->i != 0) {
        sink_push(s, 0);
    }

}

// length[0] = 19
// ...
// length[320] = 19

//

typedef struct {
    u16 *lengths;
    u64 *codes; // TODO: this probaply must not be u64. Calculate max-length of code?
    u16 *order;

    u16 len;
} Tree;

u16 tree_build(Tree *t) {

#define N 64
    u64 bl_count[N] = {0};
    u64 next_code[N];

    for(u16 i=0;i<t->len;i++) {
        u16 value = t->lengths[i];
        bl_count[value] += 1;
    }

    u64 maximum = 0;
    u64 code = 0;
    bl_count[0] = 0;
    for(u64 bits=1;bits<N;bits++) {
        code = (code + (u64) bl_count[bits - 1]) << 1;
        next_code[bits] = code;

        if(maximum < code) maximum = code;
    }

    for(u16 i=0;i<t->len;i++) {
        u16 len = t->lengths[i];
        if(len != 0) {
            t->codes[i] = next_code[len];
            next_code[len] += 1;
        } else {
            t->codes[i] = 0;
        }
    }

    u64 start = 0;
    u64 max_index = t->len;
    for(u16 i=0;i<t->len;i++) {

        u16 index = t->len;
        u64 minimum = maximum;
        for(u16 j=0;j<t->len;j++) {
            if(t->lengths[j] == 0) {
                continue;
            }
            u64 _code = t->codes[j];
            if(_code < start) {
                continue;
            }
            if(_code < minimum) {
                minimum = _code;
                index = j;
            }
        }
        if(index == t->len) {
            max_index = i;
            break;
        }
        t->order[i] = index;

        start = minimum + 1;
    }

    // for(u64 i=0;i<max_index;i++) {
    //     u16 symbol = t->order[i];

    //     u16 length = t->lengths[symbol];
    //     u64 _code = t->codes[symbol];
    //
    //     printf("0b");
    //     for(u64 j=0;j<length;j++) {
    //         printf("%u", !!(_code & (u64) (1 << j)));
    //     }
    //     printf(" (%u)\n", symbol);
    //     // printf("%u\n", symbol);
    // }

    return max_index;
}

#define tree_decode(t, m) tree_decode_impl(__FILE__, __LINE__, (t), (m))
u16 tree_decode_impl(char *file, s32 line, Tree *t, Mem *mem) {

    u8 index = 0;
    u8 bit_index = 0;
    while(index < t->len) {
        u8 bit = mem_read_u8_impl(file, line, mem, 1);

        if(bit) {
            index += 1;
            b8 broke = 0;
            while(index < t->len) {
                u16 symbol = t->order[index];
                u16 len = t->lengths[symbol];
                u64 code = t->codes[symbol];

                if(len == 0) {
                    fprintf(stderr, "%s:%d:tree_decode(%p, "Mem_fmt")\n", file, line, (void *) t, Mem_arg(*mem));
                    todo();
                }
                if((len - 1) < bit_index) todo();

                u8 bit_to_check = (1 << (len - 1 - bit_index));

                if(code & bit_to_check) {
                    broke = 1;
                    break;
                } else {
                    index += 1;
                }
            }
            if(!broke) todo();
        } else {
        }

        u16 symbol = t->order[index];
        u16 len = t->lengths[symbol];

        if(bit_index == (len - 1)) {
            return symbol;
        }

        bit_index += 1;

    }

    todo();
    return 0;
}

void tree_encode(Tree *t, Sink *s, u16 symbol) {

    u16 length = t->lengths[symbol];
    u64 _code = t->codes[symbol];

    for(u64 j=length;j>0;j--) {
        u8 bit = !!(_code & (u64) (1 << (j - 1)));
        sink_push(s, bit);
    }
}

void print(u8 *bs, u64 bs_len) {
    printf("[");
    for(u64 i=0;i<bs_len;i++) {
        if(i != 0) printf(", ");
        printf("0x%02x", bs[i]);
    }
    printf("]\n");

}

void diff(u8 *a, u64 a_len, u8 *b, u64 b_len) {

    if(b_len < a_len) {
        u8 *c = a;
        u64 c_len = a_len;
        a = b;
        a_len = b_len;
        b = c;
        b_len = c_len;
    }

    printf("[");
    for(u64 i=0;i<a_len;i++) {
        if(i != 0) printf(", ");
        if(a[i] != b[i]) {
            printf("-");
            break;
        }
        printf("0x%02x", a[i]);
    }
    printf("]\n");
}

// #define DEFLATE_64

u16 len_start_table[] = {
        3,4,5,6,7,8,9,10,11,13,
        15, 17, 19,  23,  27,  31,  35, 43,  51, 59,
        67, 83, 99, 115, 131, 163, 195, 227, 258};
u8 len_off_table[] = {
    0,0,0,0,0,0,0,0,1,1,
    1,1,2,2,2,2,3,3,3,3,
    4,4,4,4,5,5,5,5,
#ifdef DEFLATE_64
    16
#else
    0
#endif // DEFLATE_64
};

u16 dist_start_table[] = {
        1,2,3,4,5,7,9,13,17,25,
        33,49,65,97,129,193,257,385,513,769,
        1025,1537,2049,3073,4097,6145,8193,12289,16385,24577,
#ifdef DEFLATE_64
        32769, 49153
#endif // DEFLATE_64
        };
u8 dist_off_table[] = {
        0,0,0,0,1,1,2,2,3,3,
        4,4,5,5,6,6,7,7,8,8,
        9,9,10,10,11,11,12,12,13,13,
#ifdef DEFLATE_64
        14, 14
#endif // DEFLATE_64
        };

u64 my_inflate(u8 *data, u64 len, str_builder *sb) {

    Mem mem = mem_from(data, len);

    b8 decode;
    while(1) {
        if(mem_eof(&mem)) todo();

        u8 BFINAL = mem_read_u8(&mem, 1);
        u8 BTYPE = mem_read_u8(&mem, 2);

        u16 l_d_lengths[320];
        u64 l_d_codes  [320];
        u16 l_d_order  [320];

        Tree l_tree;
        Tree d_tree;

        switch(BTYPE) {
            // no compression
            case 0b00: {

                mem_read_u8(&mem, 5);
                u16 chunk_len = mem_read_u16(&mem, 16);
                u16 chunk_nlen = mem_read_u16(&mem, 16);
                u16 chunk_nnlen = ~chunk_len;

                if(chunk_nlen != chunk_nnlen) todo();
                if(mem.len < (mem.off + chunk_len)) todo();

                da_reserve(sb, sb->len + chunk_len);
                memcpy(sb->data + sb->len, mem.data + mem.off, chunk_len);
                mem.off += chunk_len;
                sb->len += chunk_len;

                decode = 0;
            } break;

            // compression with fixed Huffman codes
            case 0b01: {

                for (u16 n=0; n<=143; n++) l_d_lengths[n] = 8;
                for (u16 n=144; n<=255; n++) l_d_lengths[n] = 9;
                for (u16 n=256; n<=279; n++) l_d_lengths[n] = 7;
                for (u16 n=280; n<=287; n++) l_d_lengths[n] = 8;
                for (u16 n=0; n<32; n++) l_d_lengths[288+n] = 5;

                l_tree = (Tree) {
                    .lengths = l_d_lengths,
                        .codes   = l_d_codes,
                        .order   = l_d_order,
                        .len     = 288
                };
                tree_build(&l_tree);

                d_tree = (Tree) {
                    .lengths = &l_d_lengths[288],
                    .codes   = &l_d_codes[288],
                    .order   = &l_d_order[288],
                    .len     = 32
                };
                tree_build(&d_tree);

                decode = 1;
            } break;

            // compression with dynamic Huffman codes
            case 0b10: {

                u8 HLIT = mem_read_u8(&mem, 5);
                u8 HDIST = mem_read_u8(&mem, 5);
                u8 HCLEN = mem_read_u8(&mem, 4);

                u16 nlit = (u16) HLIT + (u16) 257;
                u8 ndist = HDIST + 1;
                u8 nclen = HCLEN + 4;

                if(!(257 <= nlit && nlit <= 286)) todo();
                if(!(1 <= ndist && ndist <= 32)) todo();
                if(!(4 <= nclen && nclen <= 19)) todo();

                u16 clcode_order[19] = {
                    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
                };
                u16 clcode_lengths[19];


                for(u8 i=0;i<nclen;i++) {
                    u16 index = clcode_order[i];
                    u16 value = mem_read_u8(&mem, 3);
                    clcode_lengths[index] = value;
                }

                for(u8 i=nclen;i<19;i++) {
                    u16 index = clcode_order[i];
                    u16 value = 0;
                    clcode_lengths[index] = value;
                }

                u64 codes[19];

                Tree tree = {
                    .lengths = clcode_lengths,
                    .codes   = codes,
                    .order   = clcode_order,

                    .len = 19,
                };
                u16 prev_max_index = tree_build(&tree);

                u16 n = 0;
                while(n < (nlit + ndist)) {
                    u16 symbol = tree_decode(&tree, &mem);

                    if(0 <= symbol && symbol <= 15) {
                        l_d_lengths[n++]= symbol;
                    } else if(symbol == 16) {
                        u8 extra_bits = mem_read_u8(&mem, 2);
                        u8 len = 3 + extra_bits;
                        if(n == 0) todo();
                        for(u8 i=0;i<len;i++) {
                            u16 last_symbol = l_d_lengths[n - 1];
                            l_d_lengths[n++] = last_symbol;
                        }

                    } else if(symbol == 17) {
                        u8 extra_bits = mem_read_u8(&mem, 3);
                        u8 zeros = 3 + extra_bits;

                        for(u8 i=0;i<zeros;i++) {
                            l_d_lengths[n++]= 0;
                        }
                    } else if(symbol == 18) {
                        u8 extra_bits = mem_read_u8(&mem, 7);
                        u8 zeros = 11 + extra_bits;

                        for(u8 i=0;i<zeros;i++) {
                            l_d_lengths[n++]= 0;
                        }
                    } else {
                        todo();
                    }
                }

                l_tree = (Tree) {
                    .lengths = l_d_lengths,
                        .codes   = l_d_codes,
                        .order   = l_d_order,
                        .len     = nlit
                };
                tree_build(&l_tree);

                d_tree = (Tree) {
                    .lengths = &l_d_lengths[nlit],
                    .codes   = &l_d_codes[nlit],
                    .order   = &l_d_order[nlit],
                    .len     = ndist
                };
                tree_build(&d_tree);

                decode = 1;

            } break;

            // error
            default: todo();
        }

        if(decode) {

            while(1) {
                u16 symbol = tree_decode(&l_tree, &mem);
                if(symbol < 256) {
                    // literal
                    da_append(sb, symbol);
                } else if(symbol == 256) {
                    break;
                } else { // 256 < symbol
                    symbol -= 257;

                    if(!(/* 0 <= symbol && */ symbol <= (sizeof(len_start_table)/sizeof(*len_start_table)))) todo();
                    u16 len_start = len_start_table[symbol];
                    u8 len_off_bits = len_off_table[symbol];
                    u16 len_off = mem_read_u16(&mem, len_off_bits);
                    u16 len = len_start + len_off;

                    u16 dist_symbol = tree_decode(&d_tree, &mem);
                    if(!(/* 0 <= dist_symbol && */ dist_symbol <= (sizeof(dist_start_table)/sizeof(*dist_start_table)))) todo();
                    u16 dist_start = dist_start_table[dist_symbol];
                    u8 dist_off_bits = dist_off_table[dist_symbol];
                    u16 dist_off = mem_read_u16(&mem, dist_off_bits);
                    u16 dist = dist_start + dist_off;

                    for(u16 i=0;i<len;i++) {
                        if(sb->len < dist) {
                            todo();
                        }
                        u8 byte = sb->data[sb->len - dist];

                        da_append(sb, byte);
                    }
                }
            }
        }

        if(BFINAL == 0b1) break;
    }

    while(mem.i != 0) {
        mem_read_u8(&mem, 1);
    }

    return mem.off;
}

typedef enum {
    DEFLATE_KIND_PLAIN,
    DEFLATE_KIND_STATIC,
    DEFLATE_KIND_DYNAMIC,
} Deflate_Kind;

b8 range_find(u16 *start_table, u8 *off_table, u64 table_len,
        u64 needle, u64 *pos, u16 *off) {

    // that could be binary search
    for(u64 j=0;j<table_len;j++) {
        u16 start = start_table[j];
        u16 range = (1 << off_table[j]) - 1;

        if((start <= needle) && (needle <= start + range)) {
            *pos = j;
            *off = needle - start;

            return 1;
        }
    }

    return 0;
}

// TODO: most of these things propably must not be u64

typedef struct {
    u64 len_pos;
    u16 len_off;
    u64 dist_pos;
    u16 dist_off;

    u64 best_len;
} Lookup;

b8 lookup_find(Lookup *l, u8 *data, u64 len, u64 i) {

    u64 index = sizeof(dist_start_table)/sizeof(*dist_start_table) - 1;
    u64 tail = (u64) dist_start_table[index] + (u64) (1 << dist_off_table[index]) - 1;
    u64 minimum_lookback = 1;

    u64 search_begin;
    if(tail < i) {
        search_begin = i - tail;
    } else {
        search_begin = 0;
    }

    u16 best_len = 0;
    u64 pos = U64_MAX;
    for(u64 j=search_begin;j<i;j++) {
        u64 k = 0;
        while((i + k < len) && (j + k < i) && data[j + k] == data[i + k]) {
            k++;
        }
        if((minimum_lookback < k) && best_len < k) {
            u64 _diff = i - j;
            // if(U16_MAX < _diff) {
            //     printf("diff = %llu, U16_MAX = %llu, i = %llu, j = %llu, tail=%llu, search_begin=%llu\n", diff, U16_MAX, tail, search_begin);
            //     asm("int3");
            //     todo();
            // }
            u16 diff = (u16) _diff;

            if(range_find(
                        len_start_table, len_off_table, sizeof(len_start_table)/sizeof(*len_start_table),
                        k, &l->len_pos, &l->len_off)
                    &&
                    range_find(
                        dist_start_table, dist_off_table, sizeof(dist_start_table)/sizeof(*dist_start_table),
                        diff, &l->dist_pos, &l->dist_off)) {
                pos = j;
                best_len = k;
            }

        }
    }

    if(pos == U64_MAX) {
        return 0;
    } else {
        l->best_len = best_len;
        return 1;
    }

}

typedef struct {
    u16 key;
    u16 lhs, rhs;
} Node;

void tree_encode_tree(Tree *c_tree, Tree *t, Sink *s) {

    u16 i = 0;
    while(i < t->len) {

        u16 index = i;
        while(index <= (i + 138) && index < t->len && t->lengths[index] == 0) {
            index += 1;
        }

        u16 zeros = index - i;
        if(zeros < 3) {
            // pass
        } else if(3 <= zeros && zeros < 11) {
            tree_encode(c_tree, s, 17);
            zeros -= 3;
            sink_push_bits(s, zeros, 3);
            i = index;
            continue;
        } else if(11 <= zeros && zeros < 139) {
            tree_encode(c_tree, s, 18);
            zeros -= 11;
            sink_push_bits(s, zeros, 7);
            i = index;
            continue;
        } else {
            todo();
        }

        index = i;
        while(index < (i + 6) && index < t->len && t->lengths[index] == t->lengths[i - 1]) {
            index += 1;
        }

        u16 repition = index - i;
        if(repition < 3) {
            tree_encode(c_tree, s, t->lengths[i]);
            i += 1;
        } else if(3 <= repition && repition < 7) {
            tree_encode(c_tree, s, 16);
            repition -= 3;
            sink_push_bits(s, repition, 2);
            i = index;
        } else {
            todo();
        }
    }
}

void tree_simulate_decoding(Tree *t, u16 lengths2[19]) {

    u16 i = 0;
    while(i < t->len) {

        u16 index = i;
        while(index <= (i + 138) && index < t->len && t->lengths[index] == 0) {
            index += 1;
        }

        u16 zeros = index - i;
        if(zeros < 3) {
            // pass
        } else if(3 <= zeros && zeros < 11) {
            lengths2[17] += 1;
            i = index;
            continue;
        } else if(11 <= zeros && zeros < 139) {
            lengths2[18] += 1;
            i = index;
            continue;
        } else {
            todo();
        }

        index = i;
        while(index < (i + 6) && index < t->len && t->lengths[index] == t->lengths[i - 1]) {
            index += 1;
        }

        u16 repition = index - i;
        if(repition < 3) {
            lengths2[t->lengths[i]] += 1;
            i += 1;
        } else if(3 <= repition && repition < 7) {
            lengths2[16] += 1;
            i = index;
        } else {
            todo();
        }

    }
}

void foo(
        u64 key_off, u64 order_off, u64 order_end,
        u16 n,
        u16 *lengths, u16 *order,               // each is '2*n' wide
        Node *nodes, u16 *stack, u16 *_lengths, // each is '2*n' wide
        u16 *node_indices                       // is 'n' wide
        ) {

    u16 m = 2 * n;

    u64 stack_len = 0;
    u64 nodes_len = 0;
    u64 _lengths_len = 0;

    u64 order_len = order_end - order_off;
    for(u64 i=1;i<order_len;i++) {

        u64 j = i;
        while(0 < j) {
            if(lengths[order[order_off + j]] < lengths[order[order_off + j - 1]]) {
                u16 t = order[order_off + j];
                order[order_off + j] = order[order_off + j - 1];
                order[order_off + j - 1] = t;
                j -= 1;
            } else {
                break;
            }
        }

    }

    // TODO: remove sanity check
    for(u16 i=0;(i + 1)<order_len;i++) {
        u16 curr = lengths[order[order_off + i]];
        u16 next = lengths[order[order_off + i + 1]];

        if(curr > next) todo();
    }

    u16 next = n;
    while(order_off + 1 < order_end) {

        u64 fst_index = order_off;
        u64 snd_index = order_off + 1;

        u64 lhs;
        if(n <= order[fst_index]) {
            lhs = node_indices[order[fst_index] - n];
        } else {
            Node node = { order[fst_index], U16_MAX, U16_MAX };
            lhs = nodes_len;
            if(m <= nodes_len) todo();
            nodes[nodes_len++] = node;
        }

        u64 rhs;
        if(n <= order[snd_index]) {
            rhs = node_indices[order[snd_index] - n];
        } else {
            Node node = { order[snd_index], U16_MAX, U16_MAX };
            rhs = nodes_len;
            if(m <= nodes_len) todo();
            nodes[nodes_len++] = node;
        }

        u16 curr = next++;
        lengths[curr] = lengths[order[fst_index]] + lengths[order[snd_index]];
        Node node = { curr, lhs, rhs };

        u64 branch = nodes_len;
        if(m <= nodes_len) todo();
        nodes[nodes_len++] = node;
        node_indices[curr - n] = branch;

        order_off += 1;
        order[order_off] = curr;

        u64 index = order_off;
        while((index + 1) < order_end && lengths[order[index + 1]] < lengths[order[index]]) {
            u16 t = order[index];
            order[index] = order[index + 1];
            order[index + 1] = t;

            index += 1;
        }

    }
    // node_print(&nodes, nodes.len - 1, 0);
    if(order[order_off] < n) {
        todo();
    }

    if(m <= stack_len) todo();
    stack[stack_len++] = nodes_len - 1;
    if(m <= _lengths_len) todo();
    _lengths[_lengths_len++] = U16_MAX;

    for(u64 i=0;i<order_end;i++) {
        lengths[key_off + i] = 0;
    }

    while(0 < stack_len) {
        u64 index = stack[stack_len - 1];
        stack_len -= 1;

        u64 length = _lengths[_lengths_len - 1];
        _lengths_len -= 1;

        Node *node = &nodes[index];

        b8 is_leaf;
        if(node->lhs == U16_MAX) {
            if(node->rhs == U16_MAX) {
                is_leaf = 1;
            } else {
                todo();
            }
        } else {
            if(node->rhs == U16_MAX) {
                todo();
            } else {
                is_leaf = 0;
            }
        }

        b8 is_key = node->key < n;

        if(is_key != is_leaf) todo();

        if(is_leaf) {
            lengths[node->key] = length;
        } else {

            u64 n;
            if(length == U16_MAX) {
                n = 1;
            } else {
                n = length + 1;
            }

            if(m <= stack_len) todo();
            stack[stack_len++] = node->lhs;
            if(m <= _lengths_len) todo();
            _lengths[_lengths_len++] = n;

            if(m <= stack_len) todo();
            stack[stack_len++] = node->rhs;
            if(m <= _lengths_len) todo();
            _lengths[_lengths_len++] = n;

        }
    }

}

void build_huffman_trees(
        Mem *mem, Tree *l_tree, Tree *d_tree, Tree *c_tree,
        u16 *lengths, u16 *order,               // each is '2*320' wide
        u64 *_codes,                            // is '320' wide
        Node *nodes, u16 *stack, u16 *_lengths, // each is '2*320' wide
        u16 *node_indices                       // is '320' wide
        ) {

    memset(lengths, 0, sizeof(lengths));
    u16 len_len  = 257;
    u64 max_dist_index = 0;
    u16 dist_off = 286;

    u16 lengths_and_codes_off = 320;

    u64 i = 0;
    while(i < mem->len) {

        Lookup l;
        u16 symbol;
        if(lookup_find(&l, mem->data, mem->len, i)) {
            symbol = 257 + l.len_pos;
            i += l.best_len;

            u16 dist_symbol = l.dist_pos;
            u64 dist_index = dist_off + dist_symbol;
            lengths[dist_index] += 1;

            if(max_dist_index < dist_index) {
                max_dist_index = dist_index;
            }
        } else {
            symbol = mem->data[i];
            i += 1;
        }

        lengths[symbol] += 1;
        if(len_len < symbol) {
            len_len = symbol + 1;
        }
    }
    lengths[256] += 1;

    u16 order_len = 0;
    for(u64 i=0;i<len_len;i++) {
        if(lengths[i] == 0) continue;
        order[order_len++] = i;
    }

    foo(0, 0, order_len,
            320,
            lengths, order,
            nodes, stack, _lengths,
            node_indices);

    *l_tree = (Tree) {
        .codes = _codes,
            .lengths = lengths,
            .order = order,

            .len = len_len
    };
    tree_build(l_tree);

    if(dist_off < max_dist_index) {

        u16 dist_len = max_dist_index - dist_off + 1;

        order_len = 0;
        for(u64 i=dist_off;i<lengths_and_codes_off;i++) {
            if(lengths[i] == 0) continue;
            order[dist_off + order_len++] = i;
        }

        foo(dist_off, dist_off, dist_off + order_len,
                320,
                lengths, order,
                nodes, stack, _lengths,
                node_indices);

        *d_tree = (Tree) {
            .codes   = &_codes[dist_off],
            .lengths = &lengths[dist_off],
            .order   = &order[dist_off],

            .len = dist_len
        };
        tree_build(d_tree);

    } else {
        d_tree->len = 0;
    }

    tree_simulate_decoding(l_tree, &lengths[2 * 320]);
    tree_simulate_decoding(d_tree, &lengths[2 * 320]);

    order_len = 0;
    for(u64 i=0;i<19;i++) {
        if(lengths[2 * 320 + i] == 0) continue;
        order[2 * 320 + order_len++] = i;
    }

    foo(0, 0, order_len,
            19,
            &lengths[2 * 320], &order[2 * 320],
            nodes, stack, _lengths,
            node_indices);

    *c_tree = (Tree) {
        .lengths = &lengths[2 * 320],
        .codes = &_codes[320],
        .order = &order[2 * 320],
        .len = 19
    };
    tree_build(c_tree);

}

void my_deflate_impl(u8 *data, u64 len, Deflate_Kind kind, str_builder *scratch, Sink *out) {

    switch(kind) {
        case DEFLATE_KIND_PLAIN: {
            u64 off = 0;
            while(off < len) {
                u64 diff = len - off;

                u16 window = U16_MAX;
                if(diff < window) {
                    window = (u16) diff;
                }
                u8 last = len == (off + (u64) window);

                sink_push(out, last); // BFINAL
                sink_push(out, 0); // BTYPE
                sink_push(out, 0);
                sink_push(out, 0); // PADDING
                sink_push(out, 0);
                sink_push(out, 0);
                sink_push(out, 0);
                sink_push(out, 0);

                sink_push_u16(out, window);
                sink_push_u16(out, ~window);

                sink_push_u8s(out, data + off, (u64) window);

                off += (u64) window;
            }
        } break;

        case DEFLATE_KIND_STATIC: {

            u16 l_d_lengths[320];
            u64 l_d_codes  [320];
            u16 l_d_order  [320];

            for (u16 n=0; n<=143; n++) l_d_lengths[n] = 8;
            for (u16 n=144; n<=255; n++) l_d_lengths[n] = 9;
            for (u16 n=256; n<=279; n++) l_d_lengths[n] = 7;
            for (u16 n=280; n<=287; n++) l_d_lengths[n] = 8;
            for (u16 n=0; n<32; n++) l_d_lengths[288+n] = 5;

            Tree l_tree;
            Tree d_tree;

            l_tree = (Tree) {
                .lengths = l_d_lengths,
                    .codes   = l_d_codes,
                    .order   = l_d_order,
                    .len     = 288
            };
            tree_build(&l_tree);

            d_tree = (Tree) {
                .lengths = &l_d_lengths[288],
                .codes   = &l_d_codes[288],
                .order   = &l_d_order[288],
                .len     = 32
            };
            tree_build(&d_tree);

            sink_push(out, 1); // BFINAL
            sink_push(out, 1); // BTYPE
            sink_push(out, 0);

            Lookup l;

            u64 i = 0;
            while(i < len) {

                if(!lookup_find(&l, data, len, i)) {
                    tree_encode(&l_tree, out, data[i++]);

                } else {
                    tree_encode(&l_tree, out, 257 + l.len_pos);
                    sink_push_bits(out, l.len_off, len_off_table[l.len_pos]);

                    tree_encode(&d_tree, out, l.dist_pos);
                    sink_push_bits(out, l.dist_off, dist_off_table[l.dist_pos]);

                    i += l.best_len;
                }


            }

            u16 symbol = 256;
            u16 length = l_tree.lengths[symbol];
            u64 _code = l_tree.codes[symbol];

            for(u64 j=length;j>0;j--) {
                u8 bit = !!(_code & (u64) (1 << (j - 1)));
                sink_push(out, bit);
            }

            sink_byte_align(out);

        } break;

        case DEFLATE_KIND_DYNAMIC: {

            u64 required_size = 12464;
            da_reserve(scratch, scratch->len + required_size);

            void *_data = scratch->data + scratch->len;
            u16 *lengths      = _data; _data = (u8 *) _data + (2 * (320 + 19)) * sizeof(u16);
            u16 *order        = _data; _data = (u8 *) _data + (2 * (320 + 19)) * sizeof(u16);
            u64 *_codes       = _data; _data = (u8 *) _data + (320 + 19) * sizeof(u64);
            Node *nodes       = _data; _data = (u8 *) _data + (2 * 320) * sizeof(Node);
            u16 *stack        = _data; _data = (u8 *) _data + (2 * 320) * sizeof(u16);
            u16 *_lengths     = _data; _data = (u8 *) _data + (2 * 320) * sizeof(u16);
            u16 *node_indices = _data; _data = (u8 *) _data + (320) * sizeof(u16);

            u64 used = (u8 *) _data - scratch->data - scratch->len;
            if(required_size < used) todo();

            memset(lengths, 0, (2 * 320 + 2 * 19) * sizeof(u16));

            Mem mem = { data, len };
            Tree l_tree, d_tree, c_tree;
            build_huffman_trees(&mem, &l_tree, &d_tree, &c_tree, lengths, order, _codes, nodes, stack, _lengths, node_indices);

            u16 clcode_order[19] = {
                16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
            };
            u8 nclen = 19;
            while(0 < nclen) {
                if(c_tree.lengths[clcode_order[nclen - 1]] == 0) {
                    nclen -= 1;
                } else {
                    break;
                }
            }
            sink_push(out, 1); // BFINAL
            sink_push(out, 0); // BTYPE
            sink_push(out, 1);

            sink_push_bits(out, l_tree.len - 257, 5);
            sink_push_bits(out, d_tree.len - 1, 5);
            sink_push_bits(out, nclen - 4, 4);

            for(u8 j=0;j<nclen;j++) {
                sink_push_bits(out, c_tree.lengths[clcode_order[j]], 3);
            }

            tree_encode_tree(&c_tree, &l_tree, out);
            tree_encode_tree(&c_tree, &d_tree, out);

            u64 j = 0;
            while(j<mem.len) {

                Lookup l;
                if(lookup_find(&l, mem.data, mem.len, j)) {
                    tree_encode(&l_tree, out, 257 + l.len_pos);
                    sink_push_bits(out, l.len_off, len_off_table[l.len_pos]);

                    tree_encode(&d_tree, out, l.dist_pos);
                    sink_push_bits(out, l.dist_off, dist_off_table[l.dist_pos]);

                    j += l.best_len;
                } else {
                    u8 symbol = mem.data[j++];
                    tree_encode(&l_tree, out, symbol);
                }

            }
            tree_encode(&l_tree, out, 256);
            sink_byte_align(out);

        } break;

        default: todo();
    }

}

void my_deflate(u8 *data, u64 len, Deflate_Kind kind, str_builder *scratch, str_builder *out) {
    Sink sink = {0};

    my_deflate_impl(data, len, kind, scratch, &sink);

    *out = (str_builder) {
        .data = sink.data,
        .len  = sink.len,
        .cap  = sink.cap
    };
}

b8 read_file(char *filepath, str_builder *sb) {

    FILE *f = fopen(filepath, "rb");
    if(!f) {
        return 0;
    }

    if(fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 0;
    }

    long n = ftell(f);

    if(fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }

    da_reserve(sb, n);
    u8 *memory = sb->data + sb->len;

    long off = 0;
    while(off < n) {
        long m = fread(memory + off, 1, n - off, f);
        if(ferror(f)) {
            fclose(f);
            return 0;
        }

        off += m;
    }

    fclose(f);

    sb->len += n;

    // mem->data = memory;
    // mem->len  = n;
    // mem->off  = 0;
    // mem->i    = 0;

    return 1;
}

// bits        clcode
// 0b000        0
// 0b001        4
// 0b010        5
// 0b011        6
// 0b100        7
// 0b101        8
// 0b110        9
// 0b1110      17
// 0b11110      3
// 0b11111     18



void node_print(Node *nodes, u64 index, u64 depth) {
    Node *node = &nodes[index];
    if(node->lhs != U64_MAX) node_print(nodes, node->lhs, depth + 1);
    for(u64 i=0;i<depth;i++) printf("\t");
    if(257 <= node->key) {
        printf("(%u)\n", node->key);
    } else {
        printf("%u\n", node->key);
    }
    if(node->rhs != U64_MAX) node_print(nodes, node->rhs, depth + 1);
}

b8 u64s_are_sorted(u64 *xs, u64 len) {

    for(u64 i=0;(i + 1)<len;i++) {
        u64 curr = xs[i];
        u64 next = xs[i + 1];

        if(next < curr) {
            return 0;
        }
    }

    return 1;
}

void bubble_sort(u64 *xs, u64 xs_len) {

    for(u64 i=1;i<xs_len;i++) {

        u64 j = i;
        while(0 < j) {
            if(xs[j] < xs[j - 1]) {
                u64 t = xs[j];
                xs[j] = xs[j - 1];
                xs[j - 1] = t;
                j -= 1;
            } else {
                break;
            }
        }
    }

}

int main_deflate(str_builder sbs[3]) {

    // char *filepath = "lorem.txt";
    char *filepath = "shakespeare.txt";
    
    sbs[0].len = 0;
    if(!read_file(filepath, &sbs[0])) return 1;

    str_builder scratch = {0};
    da_reserve(&scratch, 1024);
    scratch.len += 1024;

    sbs[1].len = 0;
    sbs[2].len = 0;
    my_deflate(sbs[0].data, sbs[0].len, DEFLATE_KIND_DYNAMIC, &sbs[2], &sbs[1]);
    printf("compressed.len = %llu\n", sbs[1].len);

    sbs[2].len = 0;
    my_inflate(sbs[1].data, sbs[1].len, &sbs[2]);
    printf("original.len = %llu\n", sbs[2].len);

    if(sbs[0].len != sbs[2].len) todo();
    if(memcmp(sbs[0].data, sbs[2].data, sbs[0].len) != 0) todo();

    sbs[2].len = 0;

    size_t input_len = sbs[1].len;
    size_t output_len = sbs[2].cap;

    tinfl_decompressor *decompressor = tinfl_decompressor_alloc();
    tinfl_status status = tinfl_decompress(decompressor,
        sbs[1].data,
        &input_len,
        sbs[2].data,
        sbs[2].data,
        &output_len,
        0);
    printf("status = %d, output_len = %zu\n", status, output_len);

    if(output_len != sbs[0].len) todo();
    if(memcmp(sbs[0].data, sbs[2].data, sbs[0].len) != 0) todo();

    return 0;
}

u32 crc_table[256];

void make_crc_table(void)
{
    for (s32 n = 0; n < 256; n++) {
        u32 c = (u32) n;
        for (s32 k = 0; k < 8; k++) {
            if (c & 1) {
                c = 0xedb88320L ^ (c >> 1);
            } else {
                c = c >> 1;
            }
        }
        crc_table[n] = c;
    }
}

b8 made_crc_table = 0;

u32 update_crc(u32 crc, u8 *buf, u64 len) {

    if(!made_crc_table) {
        make_crc_table();
        made_crc_table = 1;
    }

    u32 c = crc ^ 0xffffffffL;

    for (u64 n = 0; n < len; n++) {
        c = crc_table[(c ^ buf[n]) & 0xff] ^ (c >> 8);
    }
    return c ^ 0xffffffffL;
}

u64 my_gunzip(u8 *data, u64 len, str_builder *sb) {

    Mem mem = mem_from(data, len);

    if(mem_read_u16(&mem, 16) != 0x8b1f) todo();
    u8 cm = mem_read_u8(&mem, 8);
    u8 flg = mem_read_u8(&mem, 8);
    u32 mtime = mem_read_u32(&mem, 32);
    u8 xfl = mem_read_u8(&mem, 8);
    u8 os = mem_read_u8(&mem, 8);

    if(cm != 8) todo(); // "deflate"

    if(flg & 0x1) { // ftext

    }

    if(flg & 0x4) {  // fextra
        u16 xlen = mem_read_u16(&mem, 16);
        mem.off += xlen;
    }

    if(flg & 0x8) { // fname
        u8 *name = mem.data + mem.off;
        u64 name_len = strlen(name);

        mem.off += name_len + 1;
    }

    if(flg & 0x10) { // fcomment
        u8 *comment = mem.data + mem.off;
        u64 comment_len = strlen(comment);

        mem.off += comment_len + 1;
    }

    if(flg & 0x2) { // fhcrc
        todo();
    }

    u64 sb_off = sb->len;
    mem.off += my_inflate(mem.data + mem.off, mem.len - mem.off, sb);
    u64 blocks_len = sb->len - sb_off;

    u32 crc32 = mem_read_u32(&mem, 32);
    u32 isize = mem_read_u32(&mem, 32);

    u32 my_crc32 = update_crc(0, sb->data + sb_off, sb->len - sb_off);

    if(crc32 != my_crc32) {
        todo();
    }

    if((u32) (blocks_len) != isize) {
        todo();
    }

    return mem.off;
}

//  bit 0   FTEXT
//  bit 1   FHCRC
//  bit 2   FEXTRA
//  bit 3   FNAME
//  bit 4   FCOMMENT
//  bit 5   reserved
//  bit 6   reserved
//  bit 7   reserved

void my_gzip(u8 *data, u64 len, Deflate_Kind kind, str_builder *scratch, str_builder *sb) {

    Sink sink = {
        .data = sb->data,
        .len  = sb->len,
        .cap  = sb->cap,
        .i    = 0,
    };

    u8 flg = 0 | 0x1 | 0x4 | 0x8 | 0x10;

    sink_push_u16(&sink, 0x8b1f); // id
    sink_push_u8(&sink, 8); // cm
    sink_push_u8(&sink, flg); // flg
    sink_push_u32(&sink, 0); //mtime
    sink_push_u8(&sink, 2); // xfl
    sink_push_u8(&sink, 3); // os

    if(flg & 0x4) {
        u8 message[] = "abc";
        u8 id[2] = "69";

        u16 xlen = sizeof(message) - 1 + sizeof(id) - 1 + sizeof(u16);
        sink_push_u16(&sink, xlen);
        sink_push_u8s(&sink, id, sizeof(id) - 1);
        sink_push_u16(&sink, sizeof(message) - 1);
        sink_push_u8s(&sink, message, sizeof(message) - 1);
    }

    if(flg & 0x8) {
        u8 name[] = "foobar";
        sink_push_u8s(&sink, name, sizeof(name));
    }

    if(flg & 0x10) {
        u8 comment[] = "This is a comment!";
        sink_push_u8s(&sink, comment, sizeof(comment));
    }

    u32 crc = update_crc(0, data, len);
    u32 isize = (u32) len;

    my_deflate_impl(data, len, kind, scratch, &sink);

    sink_push_u32(&sink, crc); // crc32
    sink_push_u32(&sink, isize); // isize

    sink_byte_align(&sink);
    sb->data = sink.data;
    sb->len = sink.len;
    sb->cap = sink.cap;
}

b8 write_file(char *filepath, u8 *data, u64 len) {
    FILE *f = fopen(filepath, "wb");
    if(!f) return 0;
    
    u64 off = 0; 
    while(off < len) {
        off += fwrite(data + off, 1, len - off, f);
        if(ferror(f)) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);

    return 1;
}

#define ADLER_BASE 65521

u32 update_adler32(u32 adler, u8 *buf, u64 len) {
	u32 s1 = adler & 0xffff;
	u32 s2 = (adler >> 16) & 0xffff;

	for (u64 n = 0; n < len; n++) {
		s1 = (s1 + (u32) buf[n]) % ADLER_BASE;
		s2 = (s2 + s1)     % ADLER_BASE;
	}
	return (s2 << 16) + s1;
}

u32 swap_u32(u32 n) {
	return
		(((n & 0xff) >> 0) << 24) |
		(((n & 0xff00) >> 8) << 16) |
		(((n & 0xff0000) >> 16) << 8) |
		(((n & 0xff000000) >> 24) << 0);
}

u64 my_unzlib(u8 *data, u64 len, str_builder *sb) {

	Mem mem = mem_from(data, len);

	u8 cmf = mem_read_u8(&mem, 8);
	u8 flg = mem_read_u8(&mem, 8);
	u8 cm = cmf & 0x0f;
	u8 cinfo = (cmf & 0xf0) >> 4;
	u8 flevel = (flg & 0xc0) >> 6;

	if(cm != 8) todo();
	if(7 < cinfo) todo();
	// u64 window_size = (1 << (cinfo + 8));

	u16 n = (u16) cmf * (u16) 256 + (u16) flg;
	if(n % 31 != 0) todo();

	if(flg & 0x20) {
		u32 dictid = mem_read_u32(&mem, 32);
	}

	u64 sb_off = sb->len;
	mem.off += my_inflate(mem.data + mem.off, mem.len - mem.off, sb);

	u32 my_adler32 = update_adler32(1, sb->data + sb_off, sb->len - sb_off);
	u32 adler32 = swap_u32(mem_read_u32(&mem, 32));
	if(my_adler32 != adler32) todo();

	return mem.off;
}

void my_zlib(u8 *data, u64 len, Deflate_Kind kind, str_builder *scratch, str_builder *sb) {
    Sink sink = {
        .data = sb->data,
        .len  = sb->len,
        .cap  = sb->cap,
        .i    = 0,
    };

	u64 window_size = 32768;
	u8 cinfo = 0;
	while(window_size != 1) {
		cinfo += 1;
		window_size >>= 1;
	}
	if(cinfo < 8) todo();
	cinfo -= 8;
	u8 flevel = 3;
	u8 cm = 8;

	u8 cmf = cm | (cinfo << 4);
	u8 flg = flevel << 6;
	u16 n = ((u16) cmf * 256 + (u16) flg) % 31;
	flg += 31 - n;

	sink_push_u8(&sink, cmf);
	sink_push_u8(&sink, flg);

    my_deflate_impl(data, len, kind, scratch, &sink);

	u32 adler32 = swap_u32(update_adler32(1, data, len));

	sink_push_u32(&sink, adler32);

    sink_byte_align(&sink);
    sb->data = sink.data;
    sb->len = sink.len;
    sb->cap = sink.cap;
}

void print_bytes(u8 *data, u64 len, u64 off) {

    if(len == 0) {
        printf("[]\n");
        return;
    }

    u64 width = 8;
    u64 w = 0;

    printf("[\n  %4llu:  ", off);
    for(u64 i=0;i<len;i++) {

        u8 c = data[i];
        if(0x21 <= c && c <= 0x7f) {
            printf("'%c' ", c);
        } else {
            printf("0x%02x", c);
        }

        if((i + 1) < len) printf(", ");

        w += 1;
        if(width <= w) {
            printf("\n  %4llu:  ", off + i + 1);
            w = 0;
        }
    }
    if(w != 0) {
        printf("\n");
    }
    printf("]\n");

}

// https://en.wikipedia.org/wiki/ZIP_(file_format)

typedef struct {
    str filename;
    str content;
} File;

typedef struct {
    File *data;
    u64 len;
    u64 cap;
} Files;

u64 my_unzip(u8 *data, u64 len, str_builder *sb, Files *files) {

    Mem mem = mem_from(data, len);

    b8 is_zip64 = 0;

	u64 eocd_pos = U64_MAX;
	u64 eocd_min_size = 22;
	if(mem.len < eocd_min_size) todo();
	u64 i = mem.len - eocd_min_size;

	while(1) {
       u32 word = *(u32 *) &mem.data[i];
       if(word == 0x06054b50) {
           eocd_pos = i;
           break;
       }

	   if(i == 0) {
	       // 'End of central directory record (EOCD)' cannot be found
	       todo();
	   }
	   else i -= 1;
	}
	if(eocd_pos == U64_MAX) {
	   todo();
	}

    u64 cdfh_pos = U64_MAX;
    u64 eof = U64_MAX;
	// End of central directory record (EOCD)
    {
        mem.off = eocd_pos;
        mem.i = 0;

        u32 magic = mem_read_u32(&mem, 32);
        if(magic != 0x06054b50) todo();

        u16 disk_number = mem_read_u16(&mem, 16);
        u16 disk_where_cdfh_starts = mem_read_u16(&mem, 16);
        u16 num_cdfhs_on_this_disk = mem_read_u16(&mem, 16);
        u16 total_cdfhs = mem_read_u16(&mem, 16);
        u32 cdhs_total_size = mem_read_u32(&mem, 32);
        u32 offset_of_cdfh_start = mem_read_u32(&mem, 32);
        u16 comment_length = mem_read_u16(&mem, 16);

        // printf(
        //     "disk_number = %u\n"
        //     "disk_where_cdfh_starts = %u\n"
        //     "num_cdfhs_on_this_disk = %u\n"
        //     "total_cdfhs = %u\n"
        //     "size_central_directory = %u\n"
        //     "offset_of_cdfh_start = %u\n"
        //     "comment_length = %u\n",
        //     disk_number,
        //     disk_where_cdfh_starts,
        //     num_cdfhs_on_this_disk,
        //     total_cdfhs,
        //     size_central_directory,
        //     offset_of_cdfh_start,
        //     comment_length
        // );

        if(mem.i != 0) todo();
        if(mem.len < (mem.off + comment_length)) todo();

        u8 *extra = mem.data + mem.off;
        mem.off += comment_length;

        // printf("comment = "); print_bytes(extra, comment_length, 0);

        if(disk_number == 0xffff) is_zip64 = 1;
        if(disk_where_cdfh_starts == 0xffff) is_zip64 = 1;
        if(num_cdfhs_on_this_disk == 0xffff) is_zip64 = 1;
        if(total_cdfhs == 0xffff) is_zip64 = 1;
        if(cdhs_total_size == 0xffffffff) is_zip64 = 1;
        if(offset_of_cdfh_start == 0xffffffff) is_zip64 = 1;

        if(is_zip64) todo();

        if(disk_number != 0) todo();
        if(disk_where_cdfh_starts != 0) todo();
        if(num_cdfhs_on_this_disk != total_cdfhs) todo();

        cdfh_pos = offset_of_cdfh_start;

        if(mem.i != 0) todo();
        eof = mem.off;
    }
    if(eof == U64_MAX) todo();

	u64 cdfh_min_size = 46;
	if(mem.len <= (cdfh_pos + cdfh_min_size)) todo();

	// printf("cdfh_pos = %u\n", cdfh_pos);

    while((cdfh_pos + cdfh_min_size) <= mem.len) {
        mem.off = cdfh_pos;
        mem.i = 0;

        // TODO: maybe verify that the CDFH and the LFH
        // have the same values?

        // Central directory file header (CDFH)

        u32 relative_offset = U32_MAX;
        {
            u32 magic = mem_read_u32(&mem, 32);
            if(magic != 0x02014b50) todo();

            u16 version_made_by = mem_read_u16(&mem, 16);
            u16 version = mem_read_u16(&mem, 16);
            u16 flags = mem_read_u16(&mem, 16);
            u16 method = mem_read_u16(&mem, 16);
            u16 time = mem_read_u16(&mem, 16);
            u16 date = mem_read_u16(&mem, 16);
            u32 crc32 = mem_read_u32(&mem, 32);
            u32 compressed_size = mem_read_u32(&mem, 32);
            u32 uncompressed_size = mem_read_u32(&mem, 32);
            u16 file_name_length = mem_read_u16(&mem, 16);
            u16 extra_field_length = mem_read_u16(&mem, 16);
            u16 field_comment_length = mem_read_u16(&mem, 16);
            u16 disk_number = mem_read_u16(&mem, 16);
            u16 internal_attributes = mem_read_u16(&mem, 16);
            u32 external_attributes = mem_read_u32(&mem, 32);
            relative_offset = mem_read_u32(&mem, 32);
            if(mem.i != 0) todo();
            if(mem.len < (mem.off + file_name_length)) todo();

            u8 *file_name = mem.data + mem.off;
            mem.off += file_name_length;

            if(mem.i != 0) todo();
            if(mem.len < (mem.off + extra_field_length)) todo();

            u8 *extra = mem.data + mem.off;
            mem.off += extra_field_length;

            if(mem.i != 0) todo();
            if(mem.len < (mem.off + field_comment_length)) todo();

            u8 *field_comment = mem.data + mem.off;
            mem.off += field_comment_length;

            if(compressed_size == 0xffffffff) is_zip64 = 1;
            if(uncompressed_size == 0xffffffff) is_zip64 = 1;
            if(disk_number == 0xffff) is_zip64 = 1;
            if(relative_offset == 0xffff) is_zip64 = 1;

            if(is_zip64) todo();

            if(disk_number != 0) todo();
        }

        if(mem.i != 0) todo();
        cdfh_pos = mem.off;

        u64 lfh_min_size = 30;
        if(mem.len < ((u64) relative_offset + lfh_min_size)) todo();

        mem.off = (u64) relative_offset;
        mem.i = 0;

        // Local file header
        {
            u32 magic = mem_read_u32(&mem, 32);
            if(magic != 0x04034b50) todo();

            u16 version = mem_read_u16(&mem, 16);

            u16 flags = mem_read_u16(&mem, 16);

            if(flags & 0x08) {
                // the header is written, when the file size is
                // not known. 'Data descriptor' is following
                todo();
            }

            u16 method = mem_read_u16(&mem, 16);
            u16 time = mem_read_u16(&mem, 16);
            u16 date = mem_read_u16(&mem, 16);
            u32 crc32 = mem_read_u32(&mem, 32);
            u32 compressed_size = mem_read_u32(&mem, 32);
            u32 uncompressed_size = mem_read_u32(&mem, 32);
            u16 file_name_length = mem_read_u16(&mem, 16);
            u16 extra_field_length = mem_read_u16(&mem, 16);

            if(mem.i != 0) todo();
            if(mem.len < (mem.off + file_name_length)) todo();

            u8 *file_name = mem.data + mem.off;
            mem.off += file_name_length;

            if(mem.i != 0) todo();
            if(mem.len < (mem.off + extra_field_length)) todo();

            u8 *extra = mem.data + mem.off;
            mem.off += extra_field_length;

            if(mem.i != 0) todo();
            if(mem.len < (mem.off + compressed_size)) todo();

            u64 sb_off = sb->len;
            if(method == 8 /* deflate */) {

                u64 consumed_bytes = my_inflate(mem.data + mem.off, compressed_size, sb);
                if(consumed_bytes != compressed_size) todo();
                u64 len = sb->len - sb_off;
                if(U32_MAX < len) todo();
                if(len != uncompressed_size) todo();

            } else if(method == 0 /* none */) {
                if(compressed_size != uncompressed_size) todo();
                da_reserve(sb, sb->len + uncompressed_size);
                memcpy(sb->data + sb_off, mem.data + mem.off, compressed_size);
                sb->len += compressed_size;

            } else {
                printf("method = %u\n", method);
                todo();
            }

            str content = { (u8 *) sb_off, uncompressed_size };
            u32 my_crc32 = update_crc(0, sb->data + sb_off, content.len);
            if(my_crc32 != crc32) todo();

            mem.off += compressed_size;

            memcpy(sb->data + sb->len, file_name, file_name_length);
            str filename = { (u8 *) sb->len, file_name_length };
            sb->len += file_name_length;

            da_append(files, ((File) {
                .filename = filename,
                .content  = content
            }));

            if(compressed_size == 0xffffffff) is_zip64 = 1;
            if(uncompressed_size == 0xffffffff) is_zip64 = 1;

            if(is_zip64) todo();
        }
    }

    for(u64 i=0;i<files->len;i++) {
        File *f = &files->data[i];
        f->filename.data = sb->data + (u64) f->filename.data;
        f->content.data = sb->data + (u64) f->content.data;
    }

    return eof;
}

void my_zip(Files *files, Deflate_Kind kind, str_builder *scratch, str_builder *sb) {

    // TODO: a lot of this TODOs are about zip64

    Sink sink = {
        .data = sb->data,
        .len  = sb->len,
        .cap  = sb->cap,
        .i    = 0,
    };

    u16 disk_number = 0;
    u16 disk_where_cdfh_starts = 0;
    u16 num_cdfhs_on_this_disk = 0;
    u16 total_cdhs = 0;
    u16 comment_length = 0;

    u32 compressed_size_off = 18;
    u32 uncompressed_size_off = 20;
    u32 crc32_off = 14;
    u16 version_off = 4;
    u16 flags_off = 6;

    u64 lfh_min_size = 30;

    for(u64 i=0;i<files->len;i++) {
        File *f = &files->data[i];

        if(sink.i != 0) todo();
        u64 begin = sink.len;

        u64 lfh_size = lfh_min_size + f->filename.len;

        u64 off = sink_reserve(&sink, lfh_size);

        if(U32_MAX < f->content.len) todo();
        u32 uncompressed_size = f->content.len;
        u32 compressed_size;
        u16 method;
        if(f->content.len == 0) {
            compressed_size = 0;
            method = 0;
        } else {
            if(sink.i != 0) todo();
            u64 sink_off = sink.len;
            my_deflate_impl(
                f->content.data,
                f->content.len,
                DEFLATE_KIND_STATIC,
                scratch,
                &sink);
            if(sink.i != 0) todo();
            u64 _compressed_size = sink.len - sink_off;
            if(U32_MAX < _compressed_size) todo();
            compressed_size = (u32) _compressed_size;

            method = 8;
        }

        if(sink.i != 0) todo();
        u64 end = sink.len;

        sink.len = off;
        if(sink.cap < (sink.len + lfh_size)) todo();

        // Local file header

        u16 version = 0;
        u16 flags = 0;
        u16 time = 0;
        u16 date = 0;
        u32 crc32 = update_crc(0, f->content.data, f->content.len);
        if(U16_MAX < f->filename.len) todo();
        u16 file_name_length = (u16) f->filename.len;
        u16 extra_field_length = 0;

        sink_push_u32(&sink, 0x04034b50);
        sink_push_u16(&sink, version);
        sink_push_u16(&sink, flags);
        sink_push_u16(&sink, method);
        sink_push_u16(&sink, time);
        sink_push_u16(&sink, date);
        sink_push_u32(&sink, crc32);
        sink_push_u32(&sink, compressed_size);
        sink_push_u32(&sink, uncompressed_size);
        sink_push_u16(&sink, file_name_length);
        sink_push_u16(&sink, extra_field_length);
        if(sink.i != 0) todo();
        memcpy(sink.data + sink.len, f->filename.data, f->filename.len);
        sink.len += f->filename.len;
        sink.len += compressed_size;

        if(sink.i != 0) todo();
        if(sink.len != end) {
            todo();
        }

        if(U32_MAX < begin) todo();
    }

    if(U32_MAX < sink.len) todo();
    u32 offset_of_cdfh_start = (u32) sink.len;

    u64 start_cdfh = sink.len;

    u32 relative_offset = 0;
    for(u64 i=0;i<files->len;i++) {
        File *f = &files->data[i];

        if(U16_MAX < f->filename.len) todo();

        u16 version           = *(u16 *) (sink.data + relative_offset + version_off          );
        u16 flags             = *(u16 *) (sink.data + relative_offset + flags_off            );
        u32 compressed_size   = *(u32 *) (sink.data + relative_offset + compressed_size_off  );
        u32 uncompressed_size = *(u32 *) (sink.data + relative_offset + uncompressed_size_off);
        u32 crc32             = *(u32 *) (sink.data + relative_offset + crc32_off            );

        u16 version_made_by = 0;
        u16 method = uncompressed_size == 0 ? 0 : 8;
        u16 time = 0;
        u16 date = 0;
        if(U16_MAX < f->filename.len) todo();
        u16 file_name_length = (u16) f->filename.len;
        u16 extra_field_length = 0;
        u16 field_comment_length = 0;
        u16 disk_number = 0;
        u16 internal_attributes = 0;
        u32 external_attributes = 0;

        u64 cdfh_min_size = 46;
        if(sink.i != 0) todo();
        u64 end = sink.len + cdfh_min_size + f->filename.len;

        sink_push_u32(&sink, 0x02014b50);
        sink_push_u16(&sink, version_made_by);
        sink_push_u16(&sink, version);
        sink_push_u16(&sink, flags);
        sink_push_u16(&sink, method);
        sink_push_u16(&sink, time);
        sink_push_u16(&sink, date);
        sink_push_u32(&sink, crc32);
        sink_push_u32(&sink, compressed_size);
        sink_push_u32(&sink, uncompressed_size);
        sink_push_u16(&sink, file_name_length);
        sink_push_u16(&sink, extra_field_length);
        sink_push_u16(&sink, field_comment_length);
        sink_push_u16(&sink, disk_number);
        sink_push_u16(&sink, internal_attributes);
        sink_push_u32(&sink, external_attributes);
        sink_push_u32(&sink, relative_offset);
        if(sink.i != 0) todo();
        u64 off = sink_reserve(&sink, f->filename.len);
        memcpy(sink.data + off, f->filename.data, f->filename.len);

        if(sink.len != end) {
            todo();
        }

        num_cdfhs_on_this_disk += 1;
        total_cdhs += 1;

        relative_offset += lfh_min_size + f->filename.len + compressed_size;
    }

    u64 end_cdfh = sink.len;
    u64 d_cdfh = end_cdfh - start_cdfh;

    if(U32_MAX < d_cdfh) todo();
    u32 cdfh_total_size = (u32) d_cdfh;

    // End of central directory record (EOCD)
    sink_push_u32(&sink, 0x06054b50); // magic
    sink_push_u16(&sink, disk_number);
    sink_push_u16(&sink, disk_where_cdfh_starts);
    sink_push_u16(&sink, num_cdfhs_on_this_disk);
    sink_push_u16(&sink, total_cdhs);
    sink_push_u32(&sink, cdfh_total_size);
    sink_push_u32(&sink, offset_of_cdfh_start);
    sink_push_u16(&sink, comment_length);

    sink_byte_align(&sink);
    sb->data = sink.data;
    sb->len = sink.len;
    sb->cap = sink.cap;
}

int main_gzip(str_builder sbs[3]) {
    
    sbs[0].len = 0;
	if(!read_file("rfc1951.txt.gz", &sbs[0])) todo();
    
    sbs[1].len = 0;
	my_gunzip(sbs[0].data, sbs[0].len, &sbs[1]);
    
    sbs[0].len = 0;
	if(!read_file("rfc1951.txt", &sbs[0])) todo();
    
    printf("sbs[0] = %llu, sbs[1] = %llu\n", sbs[0].len, sbs[1].len);
	if(sbs[0].len != sbs[1].len) todo();
	if(memcmp(sbs[0].data, sbs[1].data, sbs[0].len) != 0) todo();


    sbs[0].len = 0;
	if(!read_file("rfc1952.txt", &sbs[0])) todo();
	printf("%llu\n", sbs[0].len);
    
    sbs[1].len = 0;
    sbs[2].len = 0;
	my_gzip(sbs[0].data, sbs[0].len, DEFLATE_KIND_DYNAMIC, &sbs[2], &sbs[1]);
	printf("compressed.len = %llu\n", sbs[1].len);

	if(!write_file("rfc1952.txt.gz", sbs[1].data, sbs[1].len)) todo();
    
    sbs[0].len = 0;
	my_gunzip(sbs[1].data, sbs[1].len, &sbs[0]);

    sbs[1].len = 0;
	if(!read_file("rfc1952.txt", &sbs[1])) todo();

	if(sbs[0].len != sbs[1].len) todo();
	if(memcmp(sbs[0].data, sbs[1].data, sbs[0].len) != 0) todo();

	return 0;
}

int main_zlib_miniz(str_builder sbs[3]) {
    
    sbs[0].len = 0;
	if(!read_file("rfc1950.txt", &sbs[0])) todo();
	printf("%llu\n", sbs[0].len);
    
    sbs[1].len = 0;
	da_reserve(&sbs[1], sbs[0].len);

	mz_stream stream = {0};
	stream.next_in = sbs[0].data;
	stream.avail_in = sbs[0].len;
	stream.next_out = sbs[1].data;
	stream.avail_out = sbs[1].cap;

	if(mz_deflateInit(&stream, MZ_BEST_COMPRESSION) != MZ_OK) {
		todo();
	}

	while(1) {
		int ret = mz_deflate(&stream, MZ_FINISH);
		if(ret == MZ_STREAM_END) {
			break;
		} else if(ret == MZ_OK) {
			continue;
		} else {
			printf("ret = %d\n", ret);
			todo();
		}
	}
    sbs[1].len = stream.total_out;

	printf("compressed.len = %llu\n", sbs[1].len);
    
    sbs[0].len = 0;
	my_unzlib(sbs[1].data, sbs[1].len, &sbs[0]);

	printf("original.len = %llu\n", sbs[0].len);
    
    sbs[1].len = 0;
    sbs[2].len = 0;
	my_zlib(sbs[0].data, sbs[0].len, DEFLATE_KIND_DYNAMIC, &sbs[2], &sbs[1]);
	printf("compressed.len = %llu\n", sbs[1].len);

    sbs[0].len = 0;
	stream = (mz_stream) {0};
	stream.next_in = sbs[1].data;
	stream.avail_in = sbs[1].len;
	stream.next_out = sbs[0].data;
	stream.avail_out = sbs[0].cap;

	if(mz_inflateInit(&stream) != MZ_OK) {
		todo();
	}

	while(1) {
		int ret = mz_inflate(&stream, MZ_FINISH);
		if(ret == MZ_STREAM_END) {
			break;
		} else if(ret == MZ_OK) {
			continue;
		} else {
			printf("ret = %d\n", ret);
			todo();
		}
	}
	sbs[0].len = stream.total_out;

	printf("original.len = %llu\n", sbs[0].len);

	return 0;
}

int main_zip(str_builder sbs[3]) {
    
	Files files = {0};
    
    sbs[0].len = 0;
    if(!read_file("miniz.zip", &sbs[0])) todo();
    
	if(my_unzip(sbs[0].data, sbs[0].len, &sbs[1], &files) != sbs[0].len) todo();

	printf("Extracted %llu file(s):\n", files.len);
	for(u64 i=0;i<files.len;i++) {
	   File *f = &files.data[i];
	   u32 crc32 = update_crc(0, f->content.data, f->content.len);
	   printf("    '"str_fmt"' - %llu bytes - %u\n", str_arg(f->filename), f->content.len, crc32);
	}
    
    sbs[0].len = 0;
    sbs[2].len = 0;
	my_zip(&files, DEFLATE_KIND_DYNAMIC, &sbs[2], &sbs[0]);
    
    sbs[1].len = 0;
    files.len = 0;
	if(my_unzip(sbs[0].data, sbs[0].len, &sbs[1], &files) != sbs[0].len) todo();

	printf("Extracted %llu file(s):\n", files.len);
	for(u64 i=0;i<files.len;i++) {
	   File *f = &files.data[i];
	   u32 crc32 = update_crc(0, f->content.data, f->content.len);
	   printf("    '"str_fmt"' - %llu bytes - %u\n",
	       str_arg(f->filename), f->content.len, crc32);
	}

	if(!write_file("my_miniz.zip", sbs[1].data, sbs[1].len)) {
	   todo();
	}

}

int main(void) {

    str_builder sbs[3] = {0};

    main_zip(sbs);
    main_zlib_miniz(sbs);
    main_gzip(sbs);
    main_deflate(sbs);

    return 0;
}
