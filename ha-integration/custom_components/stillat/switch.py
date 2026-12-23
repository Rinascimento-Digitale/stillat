"""Switch entities for Stillat Water protection modes."""

from __future__ import annotations

from homeassistant.components.switch import SwitchEntity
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
    async_add_entities(
        [
            StillatAwayModeSwitch(coordinator),
            StillatAutoShutoffSwitch(coordinator),
        ]
    )


class StillatAwayModeSwitch(CoordinatorEntity[StillatCoordinator], SwitchEntity):
    _attr_has_entity_name = True
    _attr_name = "Away Mode"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_away_mode"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.away_mode

    async def async_turn_on(self, **kwargs: object) -> None:
        await self.coordinator.client.set_config({"away_mode": True})
        await self.coordinator.async_request_refresh()

    async def async_turn_off(self, **kwargs: object) -> None:
        await self.coordinator.client.set_config({"away_mode": False})
        await self.coordinator.async_request_refresh()


class StillatAutoShutoffSwitch(CoordinatorEntity[StillatCoordinator], SwitchEntity):
    _attr_has_entity_name = True
    _attr_name = "Auto Shutoff"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_auto_shutoff"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.auto_shutoff

    async def async_turn_on(self, **kwargs: object) -> None:
        await self.coordinator.client.set_config({"auto_shutoff": True})
        await self.coordinator.async_request_refresh()

    async def async_turn_off(self, **kwargs: object) -> None:
        await self.coordinator.client.set_config({"auto_shutoff": False})
        await self.coordinator.async_request_refresh()
