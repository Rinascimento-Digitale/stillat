"""Button entities for Stillat Water."""

from __future__ import annotations

from homeassistant.components.button import ButtonEntity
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
            StillatMicroLeakTestButton(coordinator),
            StillatClearAlertButton(coordinator),
        ]
    )


class StillatMicroLeakTestButton(CoordinatorEntity[StillatCoordinator], ButtonEntity):
    _attr_has_entity_name = True
    _attr_name = "Run Micro-Leak Pressure Test"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_micro_leak_test"

    async def async_press(self) -> None:
        await self.coordinator.client.trigger_micro_leak_test("start")
        await self.coordinator.async_request_refresh()


class StillatClearAlertButton(CoordinatorEntity[StillatCoordinator], ButtonEntity):
    _attr_has_entity_name = True
    _attr_name = "Clear Leak Alert"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_clear_alert"

    async def async_press(self) -> None:
        await self.coordinator.client.clear_alert()
        await self.coordinator.async_request_refresh()
