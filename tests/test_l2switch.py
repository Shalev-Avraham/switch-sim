"""Test suite for the L2 switch reference model (spec in sim/l2switch.py)."""

import dataclasses

import pytest

from sim.l2switch import BROADCAST, Frame, L2Switch

A = "aa:00:00:00:00:01"
B = "aa:00:00:00:00:02"
C = "aa:00:00:00:00:03"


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

def test_learns_source_port():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    assert sw.fdb_lookup(A) == 0
    assert sw.fdb_lookup(B) is None


def test_station_move_updates_port():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    assert sw.fdb_lookup(A) == 0
    sw.receive(3, Frame(src=A, dst=B), now=1)
    assert sw.fdb_lookup(A) == 3


@pytest.mark.parametrize("src", ["01:00:5e:00:00:01", BROADCAST])
def test_multicast_source_is_not_learned(src):
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=src, dst=B), now=0)
    assert sw.fdb_lookup(src) is None


def test_same_mac_in_two_vlans():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B, vlan=10), now=0)
    sw.receive(2, Frame(src=A, dst=B, vlan=20), now=0)
    assert sw.fdb_lookup(A, vlan=10) == 0
    assert sw.fdb_lookup(A, vlan=20) == 2

def test_learns_then_forwards_unicast_to_learned_port():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    out = sw.receive(2, Frame(src=B, dst=A), now=1)
    assert out == [0]
    assert sw.counters(0)["tx"] == 1
    assert sw.counters(1)["tx"] == 1
    assert sw.counters(3)["tx"] == 1


def test_filters_when_destination_is_on_ingress_port():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    out = sw.receive(0, Frame(src=B, dst=A), now=1)
    assert out == []
    assert sw.counters(0) == {"rx": 2, "tx": 0, "drop": 0}


def test_broadcast_always_floods():
    sw = L2Switch(num_ports=4)
    assert sw.receive(0, Frame(src=A, dst=BROADCAST), now=0) == [1, 2, 3]
    assert sw.receive(1, Frame(src=B, dst=BROADCAST), now=1) == [0, 2, 3]


def test_aging_at_boundary():
    sw = L2Switch(num_ports=4, aging_time=300)
    sw.receive(0, Frame(src=A, dst=B), now=0)

    assert sw.fdb_lookup(A, now=299) == 0
    assert sw.receive(2, Frame(src=B, dst=A), now=299) == [0]

    assert sw.fdb_lookup(A, now=300) is None
    assert sw.receive(2, Frame(src=B, dst=A), now=300) == [0, 1, 3]


def test_full_fdb_stops_learning_but_continues_forwarding():
    sw = L2Switch(num_ports=4, fdb_capacity=2, aging_time=300)
    sw.receive(0, Frame(src=A, dst=C), now=0)
    sw.receive(1, Frame(src=B, dst=C), now=1)

    out = sw.receive(2, Frame(src=C, dst=A), now=2)
    assert out == [0]
    assert sw.fdb_lookup(C, now=2) is None
    assert sw.fdb_lookup(A, now=2) == 0
    assert sw.fdb_lookup(B, now=2) == 1

def test_new_frame_refreshes_age():
    sw = L2Switch(num_ports=4, aging_time=300)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    sw.receive(0, Frame(src=A, dst=B), now=200)
    assert sw.fdb_lookup(A, now=400) == 0


def test_forwarding_is_per_vlan():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B, vlan=10), now=0)
    assert sw.receive(2, Frame(src=B, dst=A, vlan=10), now=1) == [0]
    assert sw.receive(2, Frame(src=B, dst=A, vlan=20), now=1) == [0, 1, 3]

def test_known_destination_on_down_port():
    sw = L2Switch(num_ports=4)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    sw.set_port_up(0, False)
    assert sw.receive(2, Frame(src=B, dst=A), now=1) == []
    assert sw.counters(0)["tx"] == 0


def test_expired_entry_makes_room():
    sw = L2Switch(num_ports=4, fdb_capacity=1, aging_time=300)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    sw.receive(1, Frame(src=B, dst=A), now=300)
    assert sw.fdb_lookup(B, now=300) == 1
    assert sw.fdb_lookup(A, now=300) is None


def test_station_can_move_when_fdb_is_full():
    sw = L2Switch(num_ports=4, fdb_capacity=1)
    sw.receive(0, Frame(src=A, dst=B), now=0)
    sw.receive(3, Frame(src=A, dst=B), now=1)
    assert sw.fdb_lookup(A) == 3
