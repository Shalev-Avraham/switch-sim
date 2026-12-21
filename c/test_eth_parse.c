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

int main(void)
{
    printf("eth_parse tests\n");
    RUN(test_error_codes_are_distinct_and_negative);
    RUN(test_header_length_constants);
    printf("%d tests passed\n", tests_run);
    return 0;
}
