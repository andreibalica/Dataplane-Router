#ifndef _TRIE_H_
#define _TRIE_H_

#include "lib.h"
#include <arpa/inet.h>
#include <stdlib.h>

#define MASK_SIZE 31

typedef struct TrieNode {
  struct route_table_entry *route;
  struct TrieNode *zero;
  struct TrieNode *one;
} TrieNode, *Trie;

Trie init_trie(struct route_table_entry *rtable, int rtable_size);

struct route_table_entry *get_best_route_trie(Trie root, uint32_t dest_ip);

void insert_route(Trie root, struct route_table_entry *route, uint32_t prefix,
						int prefix_len, int bit_pos);

void free_trie(Trie root);

#endif /* _TRIE_H_ */