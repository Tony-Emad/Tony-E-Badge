# BG02 stack review for v1.11.1

Compared the original 45 LLVM linker frame warnings against 40 in the new build. The compiler warning threshold and task sizes are unchanged. A dash means the symbol had no frame warning in that build. Inlining and removal of unused code can change which symbols are reported.

## Limits of the review

The SDK task table in `apps/watch/app_main.c` lists the UI task at 1,408 words (5,632 bytes), the controller at 512 words (2,048 bytes) and the Bluetooth stack at 768 or 1,024 words depending on configuration. The OS API documents stack size in 32-bit words. Each number below covers one compiled function. Nested calls, library callbacks and interrupts can raise peak usage. No runtime high-water measurements, device tests or flash operations were performed.

The largest remaining frame belongs to the vendor filesystem. The gallery uses TJpgDec and direct storage reads. Vendor library internals and the exact execution contexts of those symbols could not be verified from source. Before treating this build as stable, measure stack headroom through gallery navigation, BLE transfers, alert playback, sleep/wake and update staging on recoverable hardware.

## Linker comparison

| Symbol | v1.11.0 bytes | v1.11.1 bytes | Review |
|---|---:|---:|---|
| `f_short_name_deal` | 1000 | 1000 | Vendor filesystem. Gallery uses direct flash offsets. File operations elsewhere still need runtime measurement. |
| `custom_cfg_item_write` | 808 | — | Record-sized temporary allocation, checked before use. Validates the table index and record bounds. |
| `per_process_handle` | 688 | 688 | Vendor symbol. Exact task and peak call depth unresolved. |
| `lv_obj_event` | 684 | — | Drawing workspace isolated from nested input and state events. See lv_obj_draw. |
| `f_Open` | 632 | 632 | Vendor filesystem. Gallery uses direct flash offsets. File operations elsewhere still need runtime measurement. |
| `Shadow` | 628 | 628 | Vendor DSP. Alert preview uses playback. No microphone processing requested by Tony UI. |
| `lv_draw_sw_line` | 572 | 572 | Added mask allocation checks and cleanup. Skewed lines still require multiple masks. |
| `jljpeg_hw_config_stage2` | 548 | — | Disabled unused hardware decoder in this BG02 menu build. |
| `lv_draw_sw_arc` | 548 | 548 | Radius and angle masks. No explicit arc widget in the Tony pages. Keep support for SDK drawing. |
| `hci_send_event_cmd_complete` | 540 | 540 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `hci_send_event` | 536 | 536 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `lv_btnmatrix_event` | 504 | 504 | No button matrix created by the Tony pages. Kept the SDK widget intact. |
| `EchoSuppress_Process` | 488 | 488 | Vendor DSP. Alert preview uses playback. No microphone processing requested by Tony UI. |
| `get_last_N_database` | 480 | 480 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `bt_restore_remote_device_info_opt` | 464 | 464 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `sm_run` | 464 | 464 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `NoiseSuppress_Process` | 440 | 440 | Vendor DSP. Alert preview uses playback. No microphone processing requested by Tony UI. |
| `NonlinearProcessorI` | 440 | 440 | Vendor DSP. Alert preview uses playback. No microphone processing requested by Tony UI. |
| `hmacCompute` | 436 | 436 | Vendor security library. Implementation unchanged. Check stack use during pairing on hardware. |
| `decoder_open` | 412 | — | Omitted LVGL split-JPEG registration. Direct gallery decoding retained. |
| `decoder_info` | 404 | — | Omitted LVGL split-JPEG registration. Direct gallery decoding retained. |
| `lv_draw_label` | 392 | 316 | Selection rectangle lives only in the selection helper. |
| `lv_draw_sw_rect` | 392 | 392 | Check mask allocation before drawing. Rounded controls use this path. |
| `SingleChannelNoiseSuppressorInBarkI` | 380 | 380 | Vendor DSP. Alert preview uses playback. No microphone processing requested by Tony UI. |
| `sdp_handle_service_search_attribute_request` | 376 | 376 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `f_Move` | 368 | 368 | Vendor filesystem. Gallery uses direct flash offsets. File operations elsewhere still need runtime measurement. |
| `sdp_handle_service_search_request` | 360 | 360 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `btrx_dc_compensate` | 356 | 356 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `sdp_handle_service_attribute_request` | 356 | 356 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `bb_le_decrypt` | 332 | 332 | Vendor security library. Implementation unchanged. Check stack use during pairing on hardware. |
| `bb_le_encrypt` | 332 | 332 | Vendor security library. Implementation unchanged. Check stack use during pairing on hardware. |
| `lv_img_event` | 332 | 332 | The menu uses an RGB565 thumbnail. Guarded the software transform buffers. |
| `att_handle_request` | 328 | 328 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `JL_rcsp_adv_cmd_resp` | 324 | 312 | Validated request sizes and attribute advances. Guarded missing handlers and bounded response size. |
| `IMCRA` | 320 | 320 | Vendor DSP. Alert preview uses playback. No microphone processing requested by Tony UI. |
| `sha256Compute` | 320 | 320 | Vendor security library. Implementation unchanged. Check stack use during pairing on hardware. |
| `lv_draw_img` | 316 | — | Removed the unused LVGL hardware JPEG path for this target. |
| `le_handle_extended_advertisement_report` | 312 | 312 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `tzflash_get_wps_addr` | 296 | 296 | Vendor flash driver. Storage and update paths need hardware high-water measurements. |
| `draw_border_generic` | 292 | 304 | Release outer mask only when initialized. Checked temporary buffer allocation. |
| `sdp_send_service_search_attribute_request` | 280 | 280 | Vendor Bluetooth code. Connection and discovery call depth remains unmeasured. |
| `tzflash_set_write_protect` | 276 | 272 | Vendor flash driver. Storage and update paths need hardware high-water measurements. |
| `move_kv` | 268 | 268 | Checked FlashDB record and key lengths before copying, including cache and recovery paths. |
| `tzflash_pdown_wps_recover` | 268 | 268 | Vendor flash driver. Storage and update paths need hardware high-water measurements. |
| `EccPoint_mult` | 260 | 260 | Vendor security library. Implementation unchanged. Check stack use during pairing on hardware. |
| `lv_obj_draw` | — | 388 | Drawing still has a dedicated frame. Scrollbar scratch is separate. Clip-mask allocation and registration have cleanup paths. |
