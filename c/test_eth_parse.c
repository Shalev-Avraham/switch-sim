/*
 * test_eth_parse.c - test suite for eth_parse.h.
 *
 * Each test is a small function. main() runs them in order; the first
 * failing assert aborts with file and line, which makes the CI job red.
 * Built with -Werror and AddressSanitizer + UBSan (see Makefile).
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "eth_parse.h"

static int tests_run = 0;
#define RUN(test) do { test(); tests_run++; printf("  ok  %s\n", #test); } while (0)

/* ---- contract checks (pass before the implementation exists) ---- */

static void test_error_codes_are_distinct_and_negative(void)
{
    assert(ETH_OK == 0);
    assert(ETH_ERR_NULL < 0 && ETH_ERR_SHORT < 0 && ETH_ERR_BAD_VLAN < 0);
    assert(ETH_ERR_NULL != ETH_ERR_SHORT);
    assert(ETH_ERR_SHORT != ETH_ERR_BAD_VLAN);
    assert(ETH_ERR_NULL != ETH_ERR_BAD_VLAN);
}

static void test_header_length_constants(void)
{
    assert(ETH_HDR_LEN == 2 * ETH_ALEN + 2);
    assert(ETH_VLAN_HDR_LEN == ETH_HDR_LEN + 4);
}

/* ---- behaviour tests ----
 * TODO (Step 1), one function each:
 *   - untagged IPv4 frame: fields, ethertype 0x0800, header_len 14
 *   - tagged frame: has_vlan, vlan_id, inner ethertype, header_len 18
 *   - len = 13                       -> ETH_ERR_SHORT
 *   - tagged with len = 17           -> ETH_ERR_SHORT
 *   - buf == NULL, out == NULL       -> ETH_ERR_NULL
 *   - VLAN 0 and VLAN 4095           -> ETH_ERR_BAD_VLAN
 *   - VLAN 1 and 4094 (boundaries)   -> ETH_OK
 *   - PCP/DEI bits set in TCI do not leak into vlan_id
 *   - broadcast / multicast / unicast MAC classification
 */

static int parse_with_tci(uint16_t tci, eth_hdr_t *out)
{
    uint8_t frame[ETH_VLAN_HDR_LEN] = {
        /* Destination MAC (6 bytes) */
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55,
        /* Source MAC (6 bytes) */
        0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb,
        /* TPID: */
        0x81, 0x00,
        /* TCI: Big-Endian (Network Byte Order) */
        (uint8_t)((tci >> 8) & 0xFFU),
        (uint8_t)(tci & 0xFFU),
        /* Inner EtherType: IPv4 */
        0x08, 0x00
    };

    memset(out, 0, sizeof(*out));
    return eth_parse(frame, sizeof(frame), out);
}

static void test_priority_does_not_leak_into_vlan_id(void){
    const uint8_t frame[ETH_VLAN_HDR_LEN] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, // dst
        0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, // src
        0x81, 0x00,                         // ethertype VLAN
        0xf0, 0x2a,             // TCI: PCP=7 DEI=1 VID=42
        0x08, 0x00                          // ethertype IPv4
    };
    eth_hdr_t out;
    memset(&out, 0, sizeof(out));
    assert(eth_parse(frame, sizeof(frame), &out) == ETH_OK);
    assert(out.has_vlan == 1);
    assert(out.vlan_id == 42); // PCP/DEI bits should not affect vlan_id
    assert(out.ethertype == 0x0800);
    assert(out.header_len == ETH_VLAN_HDR_LEN);
}

static void test_reserved_vlan_ids_are_rejected(void)
{
    eth_hdr_t out;
    assert(parse_with_tci(0, &out) == ETH_ERR_BAD_VLAN);
    assert(parse_with_tci(4095, &out) == ETH_ERR_BAD_VLAN);
}

static void test_boundary_vlan_ids_are_accepted(void)
{
    eth_hdr_t out;
    assert(parse_with_tci(1, &out) == ETH_OK);
    assert(out.has_vlan == 1);
    assert(out.vlan_id == 1);
    assert(parse_with_tci(4094, &out) == ETH_OK);
    assert(out.has_vlan == 1);
    assert(out.vlan_id == 4094);
}



int main(void)
{
    printf("eth_parse tests\n");
    RUN(test_error_codes_are_distinct_and_negative);
    RUN(test_header_length_constants);
    RUN(test_priority_does_not_leak_into_vlan_id);
    RUN(test_reserved_vlan_ids_are_rejected);
    RUN(test_boundary_vlan_ids_are_accepted);

    printf("%d tests passed\n", tests_run);
    return 0;
}
