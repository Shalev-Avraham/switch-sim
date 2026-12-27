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

static void test_untagged_frame(void)
{
    const uint8_t frame[ETH_HDR_LEN] = {
        /* Destination MAC (6 bytes) */
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55,
        /* Source MAC (6 bytes) */
        0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb,
        /* EtherType: IPv4 */
        0x08, 0x00
    };
    eth_hdr_t out;
    memset(&out, 0, sizeof(out));
    out.has_vlan = 1;
    out.vlan_id = 999;

    assert(eth_parse(frame, sizeof(frame), &out) == ETH_OK);
    assert(memcmp(out.dst, frame, ETH_ALEN) == 0);
    assert(memcmp(out.src, frame + ETH_ALEN, ETH_ALEN) == 0);
    assert(out.has_vlan == 0);
    assert(out.vlan_id == 0);
    assert(out.ethertype == 0x0800);
    assert(out.header_len == ETH_HDR_LEN);
}

static void test_short_frames_are_rejected(void)
{
    const uint8_t short_untagged[ETH_HDR_LEN - 1] = { 0 };
    const uint8_t short_tagged[ETH_VLAN_HDR_LEN - 1] = {
        /* Destination MAC (6 bytes) */
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55,
        /* Source MAC (6 bytes) */
        0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb,
        /* TPID: (bytes 12-13) */
        0x81, 0x00,
        /* Only 3 bytes remain (17 bytes total): valid-looking VID=42, cut mid-EtherType */
        0x00, 0x2a, 0x08
    };
    eth_hdr_t out;
    memset(&out, 0, sizeof(out));
    assert(eth_parse(short_untagged, sizeof(short_untagged), &out) == ETH_ERR_SHORT);
    memset(&out, 0, sizeof(out));
    assert(eth_parse(short_tagged, sizeof(short_tagged), &out) == ETH_ERR_SHORT);
}

static void test_null_arguments_are_rejected(void)
{
    const uint8_t frame[ETH_HDR_LEN] = { 0 };
    eth_hdr_t out;
    memset(&out, 0, sizeof(out));
    assert(eth_parse(NULL, sizeof(frame), &out) == ETH_ERR_NULL);
    assert(eth_parse(frame, sizeof(frame), NULL) == ETH_ERR_NULL);
    assert(eth_is_broadcast(NULL) == 0);
    assert(eth_is_multicast(NULL) == 0);
}

static void test_mac_classification(void)
{
    const uint8_t broadcast[ETH_ALEN]    = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
    const uint8_t multicast[ETH_ALEN]    = { 0x01, 0x00, 0x5e, 0x00, 0x00, 0x01 };
    const uint8_t unicast[ETH_ALEN]      = { 0xaa, 0x00, 0x00, 0x00, 0x00, 0x01 };
    const uint8_t almost_bcast[ETH_ALEN] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe };
    assert(eth_is_broadcast(broadcast) && eth_is_multicast(broadcast));
    assert(!eth_is_broadcast(multicast) && eth_is_multicast(multicast));
    assert(!eth_is_broadcast(unicast) && !eth_is_multicast(unicast));
    assert(!eth_is_broadcast(almost_bcast));
}


int main(void)
{
    printf("eth_parse tests\n");
    RUN(test_error_codes_are_distinct_and_negative);
    RUN(test_header_length_constants);
    RUN(test_priority_does_not_leak_into_vlan_id);
    RUN(test_reserved_vlan_ids_are_rejected);
    RUN(test_boundary_vlan_ids_are_accepted);
    RUN(test_untagged_frame);
    RUN(test_short_frames_are_rejected);
    RUN(test_null_arguments_are_rejected);
    RUN(test_mac_classification);
    printf("%d tests passed\n", tests_run);
    return 0;
}
