#include <string.h>
#include "eth_parse.h"

#define VLAN_ID_MASK 0x0FFF
#define VLAN_ID_MAX  4094

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)((p[0] << 8) | p[1]);
}

int eth_parse(const uint8_t *buf, size_t len, eth_hdr_t *out)
{
    eth_hdr_t h;

    if (buf == NULL || out == NULL) {
        return ETH_ERR_NULL;
    }
    if (len < ETH_HDR_LEN) {
        return ETH_ERR_SHORT;
    }

    memcpy(h.dst, &buf[0], 6);
    memcpy(h.src, &buf[6], 6);

    h.ethertype  = read_be16(&buf[12]);
    h.has_vlan   = 0;
    h.vlan_id    = 0;
    h.header_len = ETH_HDR_LEN;

    if (h.ethertype == ETH_TPID_8021Q) {
        if (len < ETH_VLAN_HDR_LEN) {
            return ETH_ERR_SHORT;
        }
        h.vlan_id = read_be16(&buf[14]) & VLAN_ID_MASK;
        if (h.vlan_id == 0 || h.vlan_id > VLAN_ID_MAX) {
            return ETH_ERR_BAD_VLAN;
        }
        h.has_vlan   = 1;
        h.ethertype  = read_be16(&buf[16]);
        h.header_len = ETH_VLAN_HDR_LEN;
    }

    *out = h;
    return ETH_OK;
}

int eth_is_broadcast(const uint8_t mac[ETH_ALEN])
{
    for (int i = 0; i < 6; i++) {
        if (mac[i] != 0xFF) {
            return 0;
        }
    }
    return 1;
}

int eth_is_multicast(const uint8_t mac[ETH_ALEN])
{
    return mac[0] & 1;
}
