#include "trie.h"

TrieNode *create_node() {
  TrieNode *node = malloc(sizeof(TrieNode));
  node->route = NULL;
  node->zero = NULL;
  node->one = NULL;
  return node;
}

int get_prefix_length(uint32_t mask) {
  int prefix_len = 0;

  for (int i = MASK_SIZE; i >= 0; i--)
    if ((mask >> i) & 1)
      prefix_len++;
    else
      break;

  return prefix_len;
}

Trie init_trie(struct route_table_entry *rtable, int rtable_size) {
  Trie root = create_node();

  for (int i = 0; i < rtable_size; i++) {
    uint32_t prefix = ntohl(rtable[i].prefix);
    uint32_t mask = ntohl(rtable[i].mask);
    int prefix_len = get_prefix_length(mask);
    insert_route(root, &rtable[i], prefix, prefix_len, MASK_SIZE);
  }

  return root;
}

void insert_route(Trie root, struct route_table_entry *route, uint32_t prefix,
                  int prefix_len, int bit_pos) {

  if (root == NULL)
    return;

  if (prefix_len == 0 || bit_pos < 0) {
    root->route = route;
    return;
  }

  int bit = (prefix >> bit_pos) & 1;

  if (bit == 0) {
    if (root->zero == NULL) {
      root->zero = create_node();
    }
    insert_route(root->zero, route, prefix, prefix_len - 1, bit_pos - 1);
  } else {
    if (root->one == NULL) {
      root->one = create_node();
    }
    insert_route(root->one, route, prefix, prefix_len - 1, bit_pos - 1);
  }
}

struct route_table_entry *get_best_route_trie(Trie root, uint32_t dest_ip) {
  TrieNode *node = root;
  struct route_table_entry *best_route = NULL;
  dest_ip = ntohl(dest_ip);

  for (int i = MASK_SIZE; i >= 0; i--) {
    if (!node)
      break;

    if (node->route)
      best_route = node->route;

    int bit = (dest_ip >> i) & 1;
    if (bit == 0)
      node = node->zero;
    else
      node = node->one;
  }

  if (node && node->route) {
    best_route = node->route;
  }

  return best_route;
}

void free_trie(Trie root) {
  if (root == NULL)
    return;

  free_trie(root->zero);
  free_trie(root->one);
  free(root);
}