# Related workflows for sharing sound edits

Research notes, 2026-12-14. The search covered synth editors, plug-ins,
preset tools and live mixing. It found close precedents for individual
steps. It cannot establish a first.

| Reference | Documented overlap |
| --- | --- |
| [Valhalla DSP presets](https://valhalladsp.com/faq/presets/) | Copy a preset into a message or forum post and paste it back into a plug-in. |
| [SynthMaster 2.9 manual, p. 35](https://www.kv331audio.com/synthmaster/downloads/synthmasterusermanual.pdf#page=35) | Save settings for an individual module as a partial preset. |
| [OB-6 Companion](https://apps.apple.com/us/app/ob-6-companion/id6742120159) | Copy selected settings, monitor parameters and compare A/B. |
| [Pistol Instruments Peak Editor](https://peakeditor.pistolinstruments.com/) | Compare two patches parameter by parameter. |
| [sound-to-patch](https://github.com/Akurganow/sound-to-patch) | Apply an edit list to a Vital preset through a command-line tool. |
| [Allen & Heath dLive V2.0, p. 54](https://www.allen-heath.com/content/uploads/2024/06/dLive-Firmware-Reference-Guide-V2.0.pdf#page=54) | Manual-relative scene updates use changes since recall. Level changes can transfer relatively, while other settings transfer as absolute values. |
| [Max pattrstorage](https://docs.cycling74.com/reference/pattrstorage/) | Interpolate between saved states with different interpolation rules. |

The useful demo for Memory Lab is to capture a four-part starting sound,
edit by ear, turn one knob back and send only the surviving edits in a chat.
The recipient can read each setting in musical units, preview it against
their own patch, apply it and undo it. Version 1 sends absolute targets.
Relative operations and strength are future work.
