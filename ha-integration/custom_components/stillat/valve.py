"""Valve entity for Stillat Water."""

from __future__ import annotations

from homeassistant.components.valve import ValveDeviceClass, ValveEntity, ValveEntityFeature
from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddEntitiesCallback
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from . import StillatCoordinator
from .const import DOMAIN


async def async_setup_entry(
    hass: HomeAssistant, entry: ConfigEntry, async_add_entities: AddEntitiesCallback
) -> None:
    coordinator: StillatCoordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities([StillatMainValve(coordinator)])


class StillatMainValve(CoordinatorEntity[StillatCoordinator], ValveEntity):
    _attr_device_class = ValveDeviceClass.WATER
    _attr_supported_features = ValveEntityFeature.OPEN | ValveEntityFeature.CLOSE
    _attr_reports_position = False
    _attr_has_entity_name = True
    _attr_name = "Main Water Valve"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_valve"

    @property
    def is_closed(self) -> bool | None:
        state = self.coordinator.data.valve_state
        if state == "closed":
            return True
        if state == "open":
            return False
        return None

    @property
    def is_opening(self) -> bool:
        return self.coordinator.data.valve_state == "opening"

    @property
    def is_closing(self) -> bool:
        return self.coordinator.data.valve_state == "closing"

    async def async_open_valve(self) -> None:
        await self.coordinator.client.set_valve("open")
        await self.coordinator.async_request_refresh()

    async def async_close_valve(self) -> None:
        await self.coordinator.client.set_valve("close")
        await self.coordinator.async_request_refresh()
