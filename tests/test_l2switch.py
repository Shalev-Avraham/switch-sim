"""Test suite for the L2 switch reference model (spec in sim/l2switch.py)."""

import dataclasses

import pytest

from sim.l2switch import BROADCAST, Frame, L2Switch

A = "aa:00:00:00:00:01"
B = "aa:00:00:00:00:02"


# ---- contract checks (pass before the implementation exists) ----

def test_frame_defaults_to_vlan_1():
    assert Frame(src=A, dst=B).vlan == 1


def test_frame_is_immutable():
    frame = Frame(src=A, dst=B)
    with pytest.raises(dataclasses.FrozenInstanceError):
        frame.vlan = 2  # type: ignore[misc]


def test_broadcast_constant():
    assert BROADCAST == "ff:ff:ff:ff:ff:ff"


# ---- behaviour tests ----
# Remove the skip marker once L2Switch is implemented (Step 2).

@pytest.mark.skip(reason="Step 2: L2Switch not implemented yet")
def test_unknown_dst_floods_to_all_other_up_ports():
    sw = L2Switch(num_ports=4)
    out = sw.receive(0, Frame(src=A, dst=B), now=0)
    assert out == [1, 2, 3]


# TODO (Step 2), one test each:
#   - learn, then unicast to the learned port
#   - a station moves to another port
#   - filter when the destination is on the ingress port
#   - broadcast floods
#   - a multicast source is not learned
#   - aging exactly at the boundary (now - last_seen = 299 vs. 300)
#   - a down port on ingress (drop counter) and on egress (excluded from flood)
#   - a full FDB still forwards but does not learn
#   - an invalid port raises ValueError
#   - VLAN isolation: the same MAC in two VLANs is two entries
#   - rx / tx / drop counters
