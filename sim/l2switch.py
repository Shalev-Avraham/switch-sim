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

        self._up: list[bool] = [True] * num_ports
        self._fdb: dict[tuple[int, str], tuple[int, int]] = {}
        self._counters: list[dict[str, int]] = [
            {"rx": 0, "tx": 0, "drop": 0} for _ in range(num_ports)
        ]

    def _check_port(self, port: int) -> None:
        """Raise ValueError if ``port`` is outside [0, num_ports)."""
        if not 0 <= port < self.num_ports:
            raise ValueError(f"port {port} is out of range [0, {self.num_ports})")

    def _is_multicast(self, mac: str) -> bool:
        """Return True if the I/G bit (LSB of the first octet) is set."""
        return bool(int(mac[:2], 16) & 1)

    def _learn(self, in_port: int, frame: Frame, now: int) -> None:
        """Record (vlan, src MAC) -> (in_port, now) unless multicast or FDB is full."""
        if self._is_multicast(frame.src):
            return
        key = (frame.vlan, frame.src)
        if key not in self._fdb and len(self._fdb) >= self.fdb_capacity:
            self._purge_expired(now)
            if len(self._fdb) >= self.fdb_capacity:
                return
        self._fdb[key] = (in_port, now)

    def receive(self, in_port: int, frame: Frame, now: int) -> list[int]:
        """Process one frame arriving on ``in_port`` at time ``now``.

        Returns the sorted list of egress ports ([] if dropped or filtered).
        """
        self._check_port(in_port)
        if not self._up[in_port]:
            self._counters[in_port]["drop"] += 1
            return []

        self._counters[in_port]["rx"] += 1
        self._learn(in_port, frame, now)

        if frame.dst == BROADCAST:
            dst_port = None
        else:
            dst_port = self.fdb_lookup(frame.dst, vlan=frame.vlan, now=now)

        if dst_port is None:
            egress = [p for p in range(self.num_ports) if p != in_port and self._up[p]]
        elif dst_port == in_port or not self._up[dst_port]:
            egress = []
        else:
            egress = [dst_port]

        for p in egress:
            self._counters[p]["tx"] += 1
        return egress

    def set_port_up(self, port: int, up: bool) -> None:
        """Bring a port up or down. All ports start up."""
        self._check_port(port)
        self._up[port] = bool(up)

    def fdb_lookup(self, mac: str, vlan: int = 1, now: int | None = None) -> int | None:
        """Return the port learned for (vlan, mac), or None.

        When ``now`` is given, an aged-out entry counts as missing.
        """
        entry = self._fdb.get((vlan, mac))
        if entry is None:
            return None
        port, last_seen = entry
        if now is not None and now - last_seen >= self.aging_time:
            return None
        return port
    
    def counters(self, port: int) -> dict[str, int]:
        """Return {"rx": ..., "tx": ..., "drop": ...} for ``port``."""
        self._check_port(port)
        return self._counters[port].copy()

    def _purge_expired(self, now: int) -> None:
        """Remove entries that have reached or passed aging_time at ``now``."""
        expired = [
            key
            for key, (_port, last_seen) in self._fdb.items()
            if now - last_seen >= self.aging_time
        ]
        for key in expired:
            del self._fdb[key]
