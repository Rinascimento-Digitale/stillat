"""Unit tests for the Stillat HA local API client."""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path

_API_PATH = Path(__file__).resolve().parents[1] / "custom_components" / "stillat" / "api.py"
_SPEC = importlib.util.spec_from_file_location("stillat_api", _API_PATH)
assert _SPEC and _SPEC.loader
_MOD = importlib.util.module_from_spec(_SPEC)
sys.modules["stillat_api"] = _MOD
_SPEC.loader.exec_module(_MOD)
StillatState = _MOD.StillatState


def test_stillat_state_parsing() -> None:
    raw = {
        "device_id": "stillat-9f12",
        "sensor": "ultrasonic_uart",
        "connected": True,
        "valve_state": "open",
        "flow_lpm": 0.12,
        "total_liters": 1245.6,
        "water_temp_c": 16.8,
        "pressure_bar": 3.45,
        "pressure_valid": True,
        "floor_leak": False,
        "alert": "none",
        "micro_leak_test": "pass",
        "last_test_drop_bar": 0.02,
        "away_mode": True,
        "auto_shutoff": True,
        "continuous_flow_sec": 18,
    }
    st = StillatState.from_dict(raw)
    assert st.device_id == "stillat-9f12"
    assert st.valve_state == "open"
    assert st.flow_lpm == 0.12
    assert st.total_liters == 1245.6
    assert st.pressure_bar == 3.45
    assert st.micro_leak_test == "pass"
    assert st.away_mode is True
