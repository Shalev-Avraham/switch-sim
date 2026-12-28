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
def test_unknown_dst_floods_to_all_other_up_ports():
    sw = L2Switch(num_ports=4)
    out = sw.receive(0, Frame(src=A, dst=B), now=0)
    assert out == [1, 2, 3]


def test_down_port_is_excluded_from_flood():
    sw = L2Switch(num_ports=4)
    sw.set_port_up(2, False)
    out = sw.receive(0, Frame(src=A, dst=B), now=0)
    assert out == [1, 3]


def test_frame_on_down_port_is_dropped():
    sw = L2Switch(num_ports=4)
    sw.set_port_up(0, False)
    out = sw.receive(0, Frame(src=A, dst=B), now=0)
    assert out == []
    assert sw.counters(0) == {"rx": 0, "tx": 0, "drop": 1}


def test_counters_after_flood():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    assert sw.counters(0) == {"rx": 1, "tx": 0, "drop": 0}
    assert sw.counters(1) == {"rx": 0, "tx": 1, "drop": 0}

def test_counters_returns_a_copy():
    sw = L2Switch(num_ports=4)
    snapshot = sw.counters(0)
    snapshot["rx"] = 99
    assert sw.counters(0)["rx"] == 0


@pytest.mark.parametrize("port", [-1, 4])
def test_invalid_port_raises(port):
    sw = L2Switch(num_ports=4)
    with pytest.raises(ValueError):
        sw.receive(port, Frame(src=A, dst=B), now=0)
    with pytest.raises(ValueError):
        sw.set_port_up(port, False)
    with pytest.raises(ValueError):
        sw.counters(port)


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
