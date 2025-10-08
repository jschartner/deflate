#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// #include "sdefl/sinfl.c"
// #include "sdefl/sdefl.c"

// #include "miniz/miniz.c"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long long int u64;
typedef signed int s32;
typedef unsigned char b8;

#define U16_MAX 0xffff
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
    return mem->off < mem->len && mem->i != 0;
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

    if(s->len == 0) {
        da_append(s, 0);
    }

    s->data[s->len - 1] |= (u8) (bit << s->i);

    s->i += 1;
    if(s->i == 8) {
        s->i = 0;
        da_append(s, 0);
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

void sink_push_u16(Sink *s, u16 n) {
    u16 one = 1;
    for(u64 j=0;j<16;j++) {
        sink_push(s, !!(n & (one << j)));
    }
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

#define N 32
    u64 bl_count[N] = {0};
    u64 next_code[N];

    for(u16 i=0;i<t->len;i++) {
        u16 value = t->lengths[i];
        bl_count[value] += 1;
    }

    u64 maximum = 0;
    u64 code = 0;
    bl_count[0] = 0;
    for(u64 bits=1;bits<=N;bits++) {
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




u16 len_start_table[29+2] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258,0,0};
u8 len_off_table[29+2] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0,0,0};

u16 dist_start_table[30+2] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193, 257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
u8 dist_off_table[30+2] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13,0,0};

str_builder my_inflate(u8 *data, u64 len) {

    str_builder sb = {0};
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

                da_reserve(&sb, sb.len + chunk_len);
                memcpy(sb.data + sb.len, mem.data + mem.off, chunk_len);
                mem.off += chunk_len;
                sb.len += chunk_len;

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
                u16 max_index = tree_build(&l_tree);

                // Tree *t = &l_tree; 
                // for(u64 i=0;i<max_index;i++) {
                //     u16 symbol = t->order[i];

                //     u16 length = t->lengths[symbol];
                //     u64 _code = t->codes[symbol];

                //     printf("0b");
                //     for(u64 j=0;j<length;j++) {
                //         printf("%u", !!(_code & (u64) (1 << j)));
                //     }
                //     printf(" (%u)\n", symbol);
                //     // printf("%u\n", symbol);
                // }

                d_tree = (Tree) {
                    .lengths = &l_d_lengths[nlit],
                    .codes   = &l_d_codes[nlit],
                    .order   = &l_d_order[nlit],
                    .len     = ndist
                };
                max_index = tree_build(&d_tree);

                // t = &d_tree; 
                // for(u64 i=0;i<max_index;i++) {
                //     u16 symbol = t->order[i];

                //     u16 length = t->lengths[symbol];
                //     u64 _code = t->codes[symbol];

                //     printf("0b");
                //     for(u64 j=0;j<length;j++) {
                //         printf("%u", !!(_code & (u64) (1 << j)));
                //     }
                //     printf(" (%u)\n", symbol);
                //     // printf("%u\n", symbol);
                // }

                // max_index = prev_max_index;

                // t = &tree; 
                // for(u64 i=0;i<max_index;i++) {
                //     u16 symbol = t->order[i];

                //     u16 length = t->lengths[symbol];
                //     u64 _code = t->codes[symbol];

                //     printf("0b");
                //     for(u64 j=0;j<length;j++) {
                //         printf("%u", !!(_code & (u64) (1 << j)));
                //     }
                //     printf(" (%u)\n", symbol);
                //     // printf("%u\n", symbol);
                // }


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
                    da_append(&sb, symbol);
                } else if(symbol == 256) {
                    break;
                } else { // 256 < symbol
                    symbol -= 257;

                    if(!(/* 0 <= symbol && */ symbol <= 29)) todo();
                    u16 len_start = len_start_table[symbol];
                    u8 len_off_bits = len_off_table[symbol];
                    u16 len_off = mem_read_u16(&mem, len_off_bits);
                    u16 len = len_start + len_off;

                    u16 dist_symbol = tree_decode(&d_tree, &mem);
                    if(!(/* 0 <= dist_symbol && */ dist_symbol <= 30)) todo();
                    u16 dist_start = dist_start_table[dist_symbol];
                    u8 dist_off_bits = dist_off_table[dist_symbol];
                    u16 dist_off = mem_read_u16(&mem, dist_off_bits);
                    u16 dist = dist_start + dist_off;

                    // printf("len = %u, dist = %u, i = %llu\n", len, dist, sb.len);
                    // printf("\t%llu + %llu = %llu\n", len_start, len_off, len);

                    for(u16 i=0;i<len;i++) {
                        if(sb.len < dist) {
                            todo();
                        }
                        u8 byte = sb.data[sb.len - dist];

                        da_append(&sb, byte);
                    }
                }
            }
        }

        if(BFINAL == 0b1) break;
    }
    // TODO: check for end: 'gzip', 'zlib'
    // printf("mem.len = %llu, mem.off = %llu, mem.i = %u, mem.data[mem.off] = 0x%02x\n", mem.len, mem.off, mem.i, mem.data[mem.off]);

    // if((mem.off + 1) < mem.len) todo();
    // if(mem.i != 0) todo();
    return sb;
}

typedef enum {
    DEFLATE_KIND_PLAIN,
    DEFLATE_KIND_STATIC,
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

    u64 tail = 24577;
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
            if(U16_MAX < _diff) todo();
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

str_builder my_deflate(u8 *data, u64 len, Deflate_Kind kind) {

    Sink sink = {0};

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

                sink_push(&sink, last); // BFINAL
                sink_push(&sink, 0); // BTYPE
                sink_push(&sink, 0);
                sink_push(&sink, 0); // PADDING
                sink_push(&sink, 0);
                sink_push(&sink, 0);
                sink_push(&sink, 0);
                sink_push(&sink, 0);

                sink_push_u16(&sink, window);
                sink_push_u16(&sink, ~window);

                sink_push_u8s(&sink, data + off, (u64) window);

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

            sink_push(&sink, 1); // BFINAL
            sink_push(&sink, 1); // BTYPE
            sink_push(&sink, 0);

            Lookup l;

            u64 i = 0;
            while(i < len) {

                if(!lookup_find(&l, data, len, i)) {
                    tree_encode(&l_tree, &sink, data[i++]);

                } else {
                    tree_encode(&l_tree, &sink, 257 + l.len_pos);
                    sink_push_bits(&sink, l.len_off, len_off_table[l.len_pos]);

                    tree_encode(&d_tree, &sink, l.dist_pos);
                    sink_push_bits(&sink, l.dist_off, dist_off_table[l.dist_pos]);

                    i += l.best_len;
                }


            }

            u16 symbol = 256;
            u16 length = l_tree.lengths[symbol];
            u64 _code = l_tree.codes[symbol];

            for(u64 j=length;j>0;j--) {
                u8 bit = !!(_code & (u64) (1 << (j - 1)));
                sink_push(&sink, bit);
            }

            while(sink.i != 0) {
                sink_push(&sink, 0);
            }

        } break;

        default: todo();
    }

    return (str_builder) {
        .data = sink.data,
            .len  = sink.len,
            .cap  = sink.cap
    };
}

b8 read_file(char *filepath, Mem *mem) {

    FILE *f = fopen(filepath, "rb");
    if(!f) {
        fclose(f);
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

    u8 *memory = malloc(n);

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

    mem->data = memory;
    mem->len  = n;
    mem->off  = 0;
    mem->i    = 0;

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

typedef struct {
    u16 key;
    u64 lhs, rhs;
} Node;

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


void foo(
        u64 key_off, u64 order_off, u64 order_end,
        u16 n,
        u16 *lengths, u16 *order,               // each is '2*n' wide
        Node *nodes, u64 *stack, u64 *_lengths, // each is '2*n' wide
        u64 *node_indices                       // is 'n' wide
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
            Node node = { order[fst_index], U64_MAX, U64_MAX };
            lhs = nodes_len;
            if(m <= nodes_len) todo();
            nodes[nodes_len++] = node;
        }

        u64 rhs;
        if(n <= order[snd_index]) {
            rhs = node_indices[order[snd_index] - n];
        } else {
            Node node = { order[snd_index], U64_MAX, U64_MAX };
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
    _lengths[_lengths_len++] = U64_MAX;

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
        if(node->lhs == U64_MAX) {
            if(node->rhs == U64_MAX) {
                is_leaf = 1;
            } else {
                todo();
            }
        } else {
            if(node->rhs == U64_MAX) {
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
            if(length == U64_MAX) {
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
        Mem *mem, Tree *l_tree, Tree *d_tree,
        u16 *lengths, u16 *order,             // each is '2*320' wide
        u64 *_codes                           // is '320' wide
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

    Node nodes[2 * 320];
    u64 stack[2 * 320];
    u64 _lengths[2 * 320];
    u64 node_indices[320];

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
    u16 max_index = tree_build(l_tree);

    // Tree *t = l_tree; 
    // for(u64 i=0;i<max_index;i++) {
    //     u16 symbol = t->order[i];

    //     u16 length = t->lengths[symbol];
    //     u64 _code = t->codes[symbol];

    //     printf("0b");
    //     for(u64 j=0;j<length;j++) {
    //         printf("%u", !!(_code & (u64) (1 << j)));
    //     }
    //     printf(" (%u)\n", symbol);
    //     // printf("%u\n", symbol);
    // }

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
        max_index = tree_build(d_tree);


        // t = d_tree; 
        // for(u64 i=0;i<max_index;i++) {
        //     u16 symbol = t->order[i];

        //     u16 length = t->lengths[symbol];
        //     u64 _code = t->codes[symbol];

        //     printf("0b");
        //     for(u64 j=0;j<length;j++) {
        //         printf("%u", !!(_code & (u64) (1 << j)));
        //     }
        //     printf(" (%u)\n", symbol);
        //     // printf("%u\n", symbol);
        // }

    } else {
        d_tree->len = 0;
    }

}


int main(void) {

    char *filepath = "lorem.txt"; // 366 
                                  // char *filepath = "shakespeare.txt"; // 41226

    Mem mem; 
    if(!read_file(filepath, &mem)) return 1;

    printf("mem.len = %llu\n", mem.len);

    u16 lengths[2 * 320] = {0};
    u16 order[2 * 320];
    u64 _codes[320];

    Tree l_tree, d_tree;
    build_huffman_trees(&mem, &l_tree, &d_tree, lengths, order, _codes);

    Sink sink = {0};
    {
        u64 i = 0;
        while(i<mem.len) {

            Lookup l;
            if(lookup_find(&l, mem.data, mem.len, i)) {
                tree_encode(&l_tree, &sink, 257 + l.len_pos);
                sink_push_bits(&sink, l.len_off, len_off_table[l.len_pos]);

                tree_encode(&d_tree, &sink, l.dist_pos);
                sink_push_bits(&sink, l.dist_off, dist_off_table[l.dist_pos]);

                i += l.best_len;
            } else {
                u8 symbol = mem.data[i++];
                tree_encode(&l_tree, &sink, symbol);
            }

        }
    }

    tree_encode(&l_tree, &sink, 256);
    sink_byte_align(&sink);
    printf("sink.len = %llu\n", sink.len);

    Mem mem2 = mem_from(sink.data, sink.len);

    str_builder sb = {0};
    while(1) {
        u16 symbol = tree_decode(&l_tree, &mem2);

        if(symbol < 256) {
            da_append(&sb, symbol);
        } else if(symbol == 256) {
            break;
        } else {
            symbol -= 257;

            if(!(/* 0 <= symbol && */ symbol <= 29)) todo();
            u16 len_start = len_start_table[symbol];
            u8 len_off_bits = len_off_table[symbol];
            u16 len_off = mem_read_u16(&mem2, len_off_bits);
            u16 len = len_start + len_off;

            u16 dist_symbol = tree_decode(&d_tree, &mem2);
            if(!(/* 0 <= dist_symbol && */ dist_symbol <= 30)) todo();
            u16 dist_start = dist_start_table[dist_symbol];
            u8 dist_off_bits = dist_off_table[dist_symbol];
            u16 dist_off = mem_read_u16(&mem2, dist_off_bits);
            u16 dist = dist_start + dist_off;

            for(u16 i=0;i<len;i++) {
                if(sb.len < dist) {
                    todo();
                }
                u8 byte = sb.data[sb.len - dist];

                da_append(&sb, byte);
            }
        }
    }

    printf("sb.len = %llu\n", sb.len);

    if(sb.len != mem.len) todo();
    if(memcmp(sb.data, mem.data, sb.len) != 0) todo();

    // memset(lengths, 0, sizeof(lengths))

#define M 19
    Node nodes[2 * M];
    u64 stack[2 * M];
    u64 _lengths[2 * M];
    u64 node_indices[M];

    u16 lengths2[2 * M] = {0};
    u16 order2[2 * M];
    u64 _codes2[M];

    u16 i = 0;
    while(i < l_tree.len) {

        u16 index = i;
        while(index <= (i + 138) && index < l_tree.len && l_tree.lengths[index] == 0) {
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
        while(index < (i + 6) && index < l_tree.len && l_tree.lengths[index] == l_tree.lengths[i - 1]) {
            index += 1; 
        }

        u16 repition = index - i;
        if(repition < 3) {
            lengths2[l_tree.lengths[i]] += 1;
            i += 1;
        } else if(3 <= repition && repition < 7) {
            lengths2[16] += 1;
            i = index;
        } else {
            todo();
        }

    }

    i = 0;
    while(i < d_tree.len) {

        u16 index = i;
        while(index <= (i + 138) && index < d_tree.len && d_tree.lengths[index] == 0) {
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
        while(index < (i + 6) && index < d_tree.len && d_tree.lengths[index] == d_tree.lengths[i - 1]) {
            index += 1; 
        }

        u16 repition = index - i;
        if(repition < 3) {
            lengths2[d_tree.lengths[i]] += 1;
            i += 1;
        } else if(3 <= repition && repition < 7) {
            lengths2[16] += 1;
            i = index;
        } else {
            todo();
        }

    }

    u16 order_len = 0;
    for(u64 i=0;i<19;i++) {
        if(lengths2[i] == 0) continue;
        order2[order_len++] = i;
    }

    foo(0, 0, order_len,
            19,
            lengths2, order2,
            nodes, stack, _lengths,
            node_indices);

    Tree c_tree = {
        .lengths = lengths2,
        .codes = _codes2,
        .order = order2, 
        .len = 19
    };
    u16 max_index = tree_build(&c_tree);

    // Tree *t = &c_tree; 
    // for(u64 i=0;i<max_index;i++) {
    //     u16 symbol = t->order[i];

    //     u16 length = t->lengths[symbol];
    //     u64 _code = t->codes[symbol];

    //     printf("0b");
    //     for(u64 j=0;j<length;j++) {
    //         printf("%u", !!(_code & (u64) (1 << j)));
    //     }
    //     printf(" (%u)\n", symbol);
    // }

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

    sink.len = 0;

    sink_push(&sink, 1); // BFINAL
    sink_push(&sink, 0); // BTYPE
    sink_push(&sink, 1);

    sink_push_bits(&sink, l_tree.len - 257, 5);
    sink_push_bits(&sink, d_tree.len - 1, 5);
    sink_push_bits(&sink, nclen - 4, 4);

    for(u8 j=0;j<nclen;j++) {
        sink_push_bits(&sink, c_tree.lengths[clcode_order[j]], 3);
    }

    i = 0;
    while(i < l_tree.len) {

        u16 index = i;
        while(index <= (i + 138) && index < l_tree.len && l_tree.lengths[index] == 0) {
            index += 1;
        }

        u16 zeros = index - i;
        if(zeros < 3) {
            // pass
        } else if(3 <= zeros && zeros < 11) {
            tree_encode(&c_tree, &sink, 17);
            zeros -= 3;
            sink_push_bits(&sink, zeros, 3);
            i = index; 
            continue;
        } else if(11 <= zeros && zeros < 139) {
            tree_encode(&c_tree, &sink, 18);
            zeros -= 11;
            sink_push_bits(&sink, zeros, 7);
            i = index;
            continue;
        } else {
            todo();
        }

        index = i;
        while(index < (i + 6) && index < l_tree.len && l_tree.lengths[index] == l_tree.lengths[i - 1]) {
            index += 1; 
        }

        u16 repition = index - i;
        if(repition < 3) {
            tree_encode(&c_tree, &sink, l_tree.lengths[i]);
            i += 1;
        } else if(3 <= repition && repition < 7) {
            tree_encode(&c_tree, &sink, 16);
            repition -= 3;
            sink_push_bits(&sink, repition, 2);
            i = index;
        } else {
            todo();
        }

    }

    i = 0;
    while(i < d_tree.len) {

        u16 index = i;
        while(index <= (i + 138) && index < d_tree.len && d_tree.lengths[index] == 0) {
            index += 1;
        }

        u16 zeros = index - i;
        if(zeros < 3) {
            // pass
        } else if(3 <= zeros && zeros < 11) {
            tree_encode(&c_tree, &sink, 17);
            zeros -= 3;
            sink_push_bits(&sink, zeros, 3);
            i = index; 
            continue;
        } else if(11 <= zeros && zeros < 139) {
            tree_encode(&c_tree, &sink, 18);
            zeros -= 11; 
            sink_push_bits(&sink, zeros, 7);
            i = index;
            continue;
        } else {
            todo();
        }

        index = i;
        while(index < (i + 6) && index < d_tree.len && d_tree.lengths[index] == d_tree.lengths[i - 1]) {
            index += 1; 
        }

        u16 repition = index - i;
        if(repition < 3) {
            tree_encode(&c_tree, &sink, d_tree.lengths[i]);
            i += 1;
        } else if(3 <= repition && repition < 7) {
            tree_encode(&c_tree, &sink, 16);
            repition -= 3;
            sink_push_bits(&sink, repition, 2);
            i = index;
        } else {
            todo();
        }
    }

    i = 0;
    while(i<mem.len) {

        Lookup l;
        if(lookup_find(&l, mem.data, mem.len, i)) {
            tree_encode(&l_tree, &sink, 257 + l.len_pos);
            sink_push_bits(&sink, l.len_off, len_off_table[l.len_pos]);

            tree_encode(&d_tree, &sink, l.dist_pos);
            sink_push_bits(&sink, l.dist_off, dist_off_table[l.dist_pos]);

            i += l.best_len;
        } else {
            u8 symbol = mem.data[i++];
            tree_encode(&l_tree, &sink, symbol);
        }

    }
    tree_encode(&l_tree, &sink, 256);
    sink_byte_align(&sink);

    printf("sink.len = %llu\n", sink.len);

    str_builder original = my_inflate(sink.data, sink.len);
    printf("original.len = %llu\n", original.len);

    return 0;
}

int main1(void) {

    // Mem mem = { __in_data, sizeof(__in_data) - 1 };
    Mem mem; if(!read_file("shakespeare.txt", &mem)) return 1;

    str_builder compressed = my_deflate(mem.data, mem.len, DEFLATE_KIND_STATIC);
    printf("compressed.len = %llu\n", compressed.len);

    str_builder original = my_inflate(compressed.data, compressed.len);
    printf("original.len = %llu\n", original.len);

    if(mem.len != original.len) todo();
    if(memcmp(mem.data, original.data, mem.len) != 0) todo();

    return 0;
}

// int main1(void) {
//
//     // s32 ret = sdeflate(&sdefl, out, __in_data, in_size, SDEFL_LVL_DEF);
//     // Mem mem = mem_from(out, ret);
//
//     s32 in_size = sizeof(__in_data) - 1;
//
//     str_builder out = {0};
//     da_reserve(&out, in_size * 2);
//
//     mz_stream stream = {0};
//     stream.next_in = __in_data;
//     stream.avail_in = sizeof(__in_data) - 1;
//     stream.next_out = out.data;
//     stream.avail_out = out.cap;
//     if(mz_deflateInit(&stream, MZ_BEST_COMPRESSION) != MZ_OK) todo();
//     while(1) {
//         s32 ret = mz_deflate(&stream, MZ_FINISH);
//         if(ret == MZ_STREAM_END) {
//             break;
//         }
//         if(ret != MZ_OK) {
//             todo();
//         }
//     }
//     if(mz_deflateEnd(&stream) != MZ_OK) todo();
//     str_builder out2 = my_inflate(out.data + 2, stream.total_out - 2);
//
//     printf("'%.*s' (%llu)\n", (s32) out2.len, out2.data, out2.len);
//     printf("'%.*s' (%d)\n", in_size, __in_data, in_size);
//
//     // print(out2, out2_len);
//     // print(__in_data, in_size);
//
//
//     return 0;
// }
