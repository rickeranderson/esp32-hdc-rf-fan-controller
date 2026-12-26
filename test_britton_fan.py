"""Run with Home Assistant Core 2026.12.3 in a separate Python 3.14 environment.

This starts an isolated instance with a mock button service. No physical RF
buttons or live Home Assistant instance are involved.
"""

import asyncio
from pathlib import Path
from tempfile import TemporaryDirectory

from homeassistant import bootstrap, config_entries, core, loader, setup
from homeassistant.runner import create_event_loop
from homeassistant.util.yaml import load_yaml


async def exercise(hass):
    config = load_yaml(str(Path(__file__).parent / "home-assistant/britton.yaml"))
    hass.config.skip_pip = True
    loader.async_setup(hass)
    hass.config_entries = config_entries.ConfigEntries(hass, config)
    await loader.async_get_custom_components(hass)
    if not await bootstrap.async_load_base_functionality(hass):
        raise RuntimeError("Core setup failed")
    for domain in ("homeassistant", "input_select", "script", "template"):
        if not await setup.async_setup_component(hass, domain, config):
            raise RuntimeError(f"{domain} setup failed")

    presses = []

    async def record_press(call):
        presses.extend(call.data["entity_id"])

    hass.services.async_register("button", "press", record_press)
    await hass.async_start()
    await hass.async_block_till_done()
    assert not presses
    cases = [
        ("turn_on", 100, "high", 100),
        ("turn_off", None, "off", 0),
        ("turn_on", None, "low", 33),
        ("turn_on", 0, "off", 0),
        ("turn_on", 33, "low", 33),
        ("turn_on", 66, "medium", 66),
        ("set_percentage", 1, "low", 33),
        ("set_percentage", 34, "medium", 66),
        ("set_percentage", 55, "medium", 66),
        ("set_percentage", 67, "high", 100),
        ("turn_on", None, "low", 33),
        ("set_percentage", 0, "off", 0),
    ]
    for action, percent, button, expected in cases:
        data = {"entity_id": "fan.bedroom_fan"}
        if percent is not None:
            data["percentage"] = percent
        presses.clear()
        await hass.services.async_call("fan", action, data, blocking=True)
        await hass.async_block_till_done()
        fan = hass.states.get("fan.bedroom_fan")
        assert presses == [f"button.britton_stereo_fan_{button}"], (data, presses)
        assert fan.state == ("on" if expected else "off"), (data, fan)
        assert fan.attributes["percentage"] == expected, (data, fan)
    # A second set_percentage during cooldown must not be ignored as a
    # reentrant call to the template fan's own single-mode action.
    presses.clear()
    for percent in (1, 67):
        await hass.services.async_call(
            "fan", "set_percentage",
            {"entity_id": "fan.bedroom_fan", "percentage": percent},
            blocking=True,
        )
    await hass.async_block_till_done()
    assert presses == ["button.britton_stereo_fan_low", "button.britton_stereo_fan_high"]
    assert hass.states.get("fan.bedroom_fan").attributes["percentage"] == 100
    print(f"PASS {len(cases)} individual fan requests and a queued low/high pair")


async def main():
    with TemporaryDirectory() as temp:
        hass = core.HomeAssistant(temp)
        try:
            await exercise(hass)
        finally:
            await hass.async_stop(force=True)


if __name__ == "__main__":
    asyncio.run(main(), loop_factory=create_event_loop)
