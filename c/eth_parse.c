/*
 * eth_parse.c - implementation of the contract in eth_parse.h.
 *
 * STATUS: stub. Each function compiles and returns a placeholder,
 * so CI stays green until the real implementation lands.
 *
 * Plan (see issue "Step 1"):
 *   1. NULL checks first, then length checks, then field reads.
 *   2. dst = bytes 0..5, src = bytes 6..11.
 *   3. ethertype = (buf[12] << 8) | buf[13]   (big-endian, assembled by hand)
 *   4. if ethertype == ETH_TPID_8021Q:
 *        need len >= 18
 *        tci      = (buf[14] << 8) | buf[15]
 *        vlan_id  = tci & 0x0FFF              (drop PCP and DEI)
 *        reject vlan_id 0 and 4095
 *        ethertype = (buf[16] << 8) | buf[17]
 */
#include "eth_parse.h"

int eth_parse(const uint8_t *buf, size_t len, eth_hdr_t *out)
{
    (void)buf;
    (void)len;
    (void)out;
    /* TODO: implement */
    return ETH_ERR_NULL;
}

int eth_is_broadcast(const uint8_t mac[ETH_ALEN])
{
    (void)mac;
    /* TODO: implement */
    return 0;
}

int eth_is_multicast(const uint8_t mac[ETH_ALEN])
{
    (void)mac;
    /* TODO: implement */
    return 0;
}
