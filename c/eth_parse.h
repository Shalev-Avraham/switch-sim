/*
 * eth_parse.h - Ethernet II header parser (with optional 802.1Q VLAN tag).
 *
 * This header is the contract. The tests in test_eth_parse.c check
 * behaviour against it, never against the implementation details.
 *
 * Frame layout on the wire (all multi-byte fields are big-endian):
 *
 *   untagged:  | dst (6) | src (6) | ethertype (2) | payload ...
 *   tagged:    | dst (6) | src (6) | 0x8100 (2) | TCI (2) | ethertype (2) | payload ...
 *
 *   TCI = | PCP (3 bits) | DEI (1 bit) | VLAN ID (12 bits) |
 */
#ifndef ETH_PARSE_H
#define ETH_PARSE_H

#include <stddef.h>
#include <stdint.h>

#define ETH_ALEN          6
#define ETH_HDR_LEN       14
#define ETH_VLAN_HDR_LEN  18
#define ETH_TPID_8021Q    0x8100

typedef struct {
    uint8_t  dst[ETH_ALEN];
    uint8_t  src[ETH_ALEN];
    uint16_t ethertype;   /* host byte order; the inner type when tagged */
    int      has_vlan;    /* 1 if an 802.1Q tag is present, else 0 */
    uint16_t vlan_id;     /* 12 bits; valid only if has_vlan */
    size_t   header_len;  /* 14 without a tag, 18 with one */
} eth_hdr_t;

enum {
    ETH_OK           =  0,
    ETH_ERR_NULL     = -1,  /* buf or out is NULL */
    ETH_ERR_SHORT    = -2,  /* len < 14, or len < 18 when tagged */
    ETH_ERR_BAD_VLAN = -3   /* VLAN ID 0 or 4095 (reserved) */
};

/*
 * Parse the Ethernet header at buf[0..len).
 * Returns ETH_OK and fills *out, or a negative ETH_ERR_* code.
 * Reads bytes one at a time: no unaligned multi-byte loads, no ntohs on a cast pointer.
 */
int eth_parse(const uint8_t *buf, size_t len, eth_hdr_t *out);

/* 1 if mac is ff:ff:ff:ff:ff:ff, else 0. */
int eth_is_broadcast(const uint8_t mac[ETH_ALEN]);

/* 1 if the I/G bit (least significant bit of the first octet) is set, else 0.
 * Note: broadcast is also multicast by this definition. */
int eth_is_multicast(const uint8_t mac[ETH_ALEN]);

#endif /* ETH_PARSE_H */
