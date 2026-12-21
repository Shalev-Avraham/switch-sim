"""Reference model of a Layer-2 Ethernet switch.

This is the "golden model": a simple, obviously correct description of
what the switch should do. Speed is not a goal; correctness and
readability are. Tests check behaviour against the rules below.

Behaviour rules (the spec):
  1. A port number outside [0, num_ports) raises ValueError.
  2. A frame that arrives on a port that is down is dropped: receive()
     returns [] and that port's "drop" counter goes up by 1.
  3. Learning: the FDB key is (vlan, src MAC) and the value is the
     ingress port plus the time it was last seen. A station that moves
     to another port is updated.
  4. A multicast or broadcast source address is never learned.
  5. A broadcast or unknown destination is flooded to every port that
     is up, except the ingress port.
  6. A known destination goes out of its port only. If that port is the
     ingress port, the frame is filtered: receive() returns [].
  7. Aging: an entry with now - last_seen >= aging_time does not exist.
  8. A full FDB stops learning, but forwarding continues.

Time is a parameter (``now``) rather than a call to time.time(), so the
aging tests are deterministic: no sleeps, no flakiness.
"""

from __future__ import annotations

from dataclasses import dataclass

BROADCAST = "ff:ff:ff:ff:ff:ff"


@dataclass(frozen=True)
class Frame:
    """The parts of an Ethernet frame the switch looks at."""

    src: str  # "aa:bb:cc:dd:ee:01"
    dst: str
    vlan: int = 1


class L2Switch:
    """A Layer-2 switch with MAC learning, flooding, filtering and aging."""

    def __init__(self, num_ports: int, fdb_capacity: int = 1024, aging_time: int = 300) -> None:
        self.num_ports = num_ports
        self.fdb_capacity = fdb_capacity
        self.aging_time = aging_time
        # TODO (Step 2): port state, FDB, counters

    def receive(self, in_port: int, frame: Frame, now: int) -> list[int]:
        """Process one frame arriving on ``in_port`` at time ``now``.

        Returns the sorted list of egress ports ([] if dropped or filtered).
        """
        raise NotImplementedError

    def set_port_up(self, port: int, up: bool) -> None:
        """Bring a port up or down. All ports start up."""
        raise NotImplementedError

    def fdb_lookup(self, mac: str, vlan: int = 1, now: int | None = None) -> int | None:
        """Return the port learned for (vlan, mac), or None.

        When ``now`` is given, an aged-out entry counts as missing.
        """
        raise NotImplementedError

    def counters(self, port: int) -> dict[str, int]:
        """Return {"rx": ..., "tx": ..., "drop": ...} for ``port``."""
        raise NotImplementedError
