"""Local HTTP API client for Stillat Water controllers."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any


@dataclass(slots=True)
class StillatState:
    device_id: str
    sensor: str
    connected: bool
    valve_state: str
    flow_lpm: float
    total_liters: float
    water_temp_c: float
    pressure_bar: float
    pressure_valid: bool
    floor_leak: bool
    alert: str
    micro_leak_test: str
    last_test_drop_bar: float
    away_mode: bool
    auto_shutoff: bool
    continuous_flow_sec: int

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> StillatState:
        return cls(
            device_id=str(data.get("device_id", "stillat")),
            sensor=str(data.get("sensor", "ultrasonic_uart")),
            connected=bool(data.get("connected", False)),
            valve_state=str(data.get("valve_state", "unknown")),
            flow_lpm=float(data.get("flow_lpm", 0.0)),
            total_liters=float(data.get("total_liters", 0.0)),
            water_temp_c=float(data.get("water_temp_c", 0.0)),
            pressure_bar=float(data.get("pressure_bar", 0.0)),
            pressure_valid=bool(data.get("pressure_valid", False)),
            floor_leak=bool(data.get("floor_leak", False)),
            alert=str(data.get("alert", "none")),
            micro_leak_test=str(data.get("micro_leak_test", "idle")),
            last_test_drop_bar=float(data.get("last_test_drop_bar", 0.0)),
            away_mode=bool(data.get("away_mode", False)),
            auto_shutoff=bool(data.get("auto_shutoff", True)),
            continuous_flow_sec=int(data.get("continuous_flow_sec", 0)),
        )


class StillatApiClient:
    """Async HTTP client talking directly to a Stillat board over LAN."""

    def __init__(self, session: Any, host: str, port: int = 80) -> None:
        self._session = session
        self._base = f"http://{host}:{port}"

    async def get_status(self) -> StillatState:
        async with self._session.get(f"{self._base}/api/v1/status", timeout=5) as resp:
            resp.raise_for_status()
            return StillatState.from_dict(await resp.json())

    async def set_valve(self, action: str) -> StillatState:
        async with self._session.post(
            f"{self._base}/api/v1/valve", json={"action": action}, timeout=5
        ) as resp:
            resp.raise_for_status()
            return StillatState.from_dict(await resp.json())

    async def trigger_micro_leak_test(self, action: str = "start") -> StillatState:
        async with self._session.post(
            f"{self._base}/api/v1/test/microleak", json={"action": action}, timeout=5
        ) as resp:
            resp.raise_for_status()
            return StillatState.from_dict(await resp.json())

    async def set_config(self, payload: dict[str, Any]) -> StillatState:
        async with self._session.post(
            f"{self._base}/api/v1/config", json=payload, timeout=5
        ) as resp:
            resp.raise_for_status()
            return StillatState.from_dict(await resp.json())

    async def clear_alert(self) -> StillatState:
        async with self._session.post(f"{self._base}/api/v1/alert/clear", timeout=5) as resp:
            resp.raise_for_status()
            return StillatState.from_dict(await resp.json())
