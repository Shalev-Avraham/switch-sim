#ifndef ETH_PARSE_H
#define ETH_PARSE_H

#include <stdint.h>
#include <stddef.h>

#define ETH_ALEN          6
#define ETH_HDR_LEN       14
#define ETH_VLAN_HDR_LEN  18
#define ETH_TPID_8021Q    0x8100

typedef struct {
    uint8_t dst[6];
    uint8_t src[6];
    uint16_t ethertype;
    int has_vlan;
    uint16_t vlan_id;
    size_t header_len;
} eth_hdr_t;

enum {
    ETH_OK = 0,
    ETH_ERR_NULL = -1,
    ETH_ERR_SHORT = -2,
    ETH_ERR_BAD_VLAN = -3
};

int eth_parse(const uint8_t *buf, size_t len, eth_hdr_t *out);
int eth_is_broadcast(const uint8_t mac[ETH_ALEN]);
int eth_is_multicast(const uint8_t mac[ETH_ALEN]);

#endif
