# Status

Work in progress. Many things is broken. <br>
It can boot image from *`\EFI\BOOT\BOOTAA64.efi`* in a FAT partition (FAT32 tested);<br>
GRUB booting tested. A mainline Linux 6.x kernel (Debian installer one) boots from GRUB once the DT is patched - see [Linux framebuffer console](#linux-framebuffer-console);<br>
Working params: `console=tty0 earlycon=simplefb,0x7ec50000 video=simplefb:on nomodeset clk_ignore_unused pd_ignore_unused regulator_ignore_unused maxcpus=1 nosmp nokaslr panic=30` - `nosmp` only because secondary CPU bringup is still unstable, not because of the GIC.<br>
tiny11 aa64 installer booted, win 10 too, need to port touch panel driver from nabu &| fix sysirq

## TODO:

### Bootchain / firmware
- [x] **MSDC0**, ~~MSDC1~~, **Block IO** <br>
- [x] MSDC0 DMA and switching from 50MHz to HS200 SDR (ddr is way too complicated >n<)
- [x] **Custom** *`bootaa64.efi`* **booting from EMMC** (TESTED)
- [x] **Watchdog timer** kicking/turning off properly
- [x] **Normal ACPI Tables** (+ BGRT still missing)
- [x] GPIO buttons as arrow keys in an early state - dropped, no sence
- [ ] Make BDS see anything else except FAT, idk how and probably its useless _^-^_
- [ ] USB OTG host mode (xHCI) - without it there is no keyboard in GRUB/BDS
- [ ] UART Testing (`0x11002000`)
- [ ] GICv3 Mode (currently enforced GICv2)
- [ ] SYSIRQ - proprietary MTK interrupt controller, needs its own driver
- [ ] SPI / SMBus
- [ ] I2C
- [ ] GPIO driver
- [ ] Touchscreen: NT36525B / FT8006S / ICNL9911C / ILI9882N

### Linux
- [x] Boot kernel from GRUB with `devicetree` on the ESP
- [x] Framebuffer console: `simple-framebuffer` DT node on top of SimpleFbDxe
- [x] `iso-scan` install media on NTFS (hd-media initrd has `ntfs3`)
- [ ] 8-core SMP boot (only `maxcpus=1 nosmp` is stable now)
- [ ] Real `dandelion` DTS instead of the stock Android one
- [ ] DRM/DSI panel driver (`mtk_drm` + `panel`) instead of a fixed simplefb
- [ ] Touchscreen + buttons under Linux (`mt6357keys` node exists)
- [ ] Test the linux with a new fixes (every time, forever)

### Windows on ARM64
- [x] tiny11 / win10 ARM64 installers boot
- [x] `testsigning`, `nointegritychecks`, `sdbus`/`sdstor` Start=0 in the image
- [ ] MSDC StorPort miniport - in-box SDHCI driver does not speak MTK MSDC registers, so Windows dies with `INACCESSIBLE_BOOT_DEVICE`
- [ ] DSDT device nodes for `mmc0`/GPIO/PMIC - current DSDT has only `Device (CPU0)`
- [ ] Touch panel driver port from nabu
- [ ] SYSIRQ for Windows interrupts
- [ ] `BasicDisplay` really driving 720x1280 (Win11 falls back to a small mode otherwise)

# Features:
| Feature  | Status | Description |
| ------------- | ------------- | ------------------------------ |
| Flashing |  Works | You can flash image via `fastboot flash boot [image.img]`. |
| SimpleFB |  Works | Text mode is reliable; GOP reports a standard 720x1280 mode over a 736 px hardware pitch. |
| Linux console |  Works | `fbcon` on `simple-framebuffer` gives a real text console on the panel (90x80 chars). |
| Logging |  Partially | FrameBufferSerialLib works, but coloring/ESC seqs are broken. |
| EMMC |  Works | Works at 50MHz 8-bit SDR; DMA mode |
| DDR | Works | Yep, now the memory map is fixed! |
| SDMMC |  Not Tested | MSDC1?... idk |
| SPI |  Broken | SPI code/driver is missing. |
| I2C |  Broken | Same as a SPI. |
| Touchscreen | Broken | There are no NT36xxx/FT8006S driver right now. |
| BDS | Works | `BdsDxe` works smoothly. |
| UEFI Shell | Works | Boots into UEFI shell. |
| GRUB | Works | Ubuntu signed `grubaa64.efi` as `\EFI\BOOT\BOOTAA64.EFI`, plain `grub.cfg` next to it. |
| GPIO | Broken | Driver is missing. |
| WDT | Works | WDT is turned off right now. |
| SMBIOS | Works | SMBIOS tables succesful creating, fixed for the current device |
| GIC/INTS | Partially | GICv3 is present in DT as `arm,gic-v3`, EDKII side is on enforced GICv2. |
| SYSIRQ | Broken | ...This SoC has proprietary SYSIRQ Interrupt controller, idk what can I do... >_< |
| etc. | ??? | no drivers... -_-|

## Linux framebuffer console

The stock DT (`boot_fdt.dtb` from the Android boot image) has **no** `simple-framebuffer`
node and its `/memory` is a 512 MiB placeholder that LK normally patches at boot.
With a static DTB we have to do both ourselves:

```dts
/ {
    memory {
        /* was 0x20000000 (512M), real dandelion has 2G */
        reg = <0x0 0x40000000 0x0 0x80000000>;
    };

    framebuffer@7ec50000 {
        compatible = "simple-framebuffer";
        reg = <0x0 0x7ec50000 0x0 0x47e000>;   /* 2944 * 1600 */
        width = <720>;
        height = <1280>;                        /* GOP mode, panel scans 1600 lines */
        stride = <2944>;                        /* 736 px * 4, the OVL0 pitch */
        format = "a8r8g8b8";
        status = "okay";
    };

    reserved-memory {
        framebuffer@7ec50000 {
            reg = <0x0 0x7ec50000 0x0 0x47e000>;
            no-map;                             /* else the kernel eats the screen */
        };
    };
};
```

GRUB side - no `gfxterm`, otherwise the OVL pitch and the 720/736 mismatch show up as
colored boxes instead of a menu:

```
set gfxpayload=keep
terminal_output console

menuentry "Debian installer - simplefb" {
    search --no-floppy --file --set=root /EFI/debian/vmlinuz
    devicetree /EFI/debian/dandelion_fb.dtb
    linux /EFI/debian/vmlinuz console=tty0 earlycon=simplefb,0x7ec50000 video=simplefb:on \
          nomodeset consoleblank=0 clk_ignore_unused pd_ignore_unused regulator_ignore_unused \
          maxcpus=1 nosmp nokaslr loglevel=7 panic=30 iso-scan/filename=/debian-netinst.iso
    initrd /EFI/debian/initrd.gz
}
```

`clk_ignore_unused` / `pd_ignore_unused` / `regulator_ignore_unused` are not cosmetic:
CCF and the power domains do not know about the DSI/MM clocks that UEFI already enabled,
so without them the panel loses its clock and the picture dies mid-boot.

## ATTENTION
The main target is a dandelion(2GB), it's not tested on a angelica/other 3-4gb ram garden/blossom devices and they're are not recommended and I guess that it'll detect 2gb of ram only on them<br>
flash ts at ur own risk, good luck =)



### Issues
EMMC DDR is way too complex >n< <br>
Secondary CPU bringup / SYSIRQ are unstable, `nosmp` is the workaround for now

# Building
First, clone EDK2:
```
git clone https://github.com/tianocore/edk2 --recursive -b edk2-stable202302
git clone https://github.com/tianocore/edk2-platforms.git
```
Deps:
iasl gcc-aarch64-linux-gnu fastboot adb uuid-dev mkbootimg git
Run `./firstrun.sh`; <br>
Then, `./build.sh` for building or `./baf.sh` for building and flasing;<br>
This should make a boot-uefi.img to be flashed/booted via fastboot.

# Notes
* RTFM;
* KISS;
* DO NOT fake RCA/Response/CMD. (except fake r1)

# Credits
[edk2-exynos7885](https://github.com/sonic011gamer/edk2-exynos7885/) - edk2-mt6765 <br>
[edk2-mt6765](https://github.com/xiaomi-blossom-dev/edk2-mt6765) - forked <br>
[edk2-mtk](https://github.com/linux-mediatek/edk2-mtk) - idea source, WDT turn off code<br>
[vector-edk](https://github.com/hackedteam/vector-edk) - NtfsDxe base<br>
[edk2](https://github.com/tianocore/edk2) - the whole thing, obviously<br>
[edk2-platforms](https://github.com/tianocore/edk2-platforms) - common platform code<br>
[mtkclient](https://github.com/bkerler/mtkclient) - unbrick / partition dumps<br>

Bootloader and userspace bits used to actually load an OS on top of this firmware:
* [GRUB 2.06 arm64 (Ubuntu signed build)](https://packages.ubuntu.com/jammy/grub-efi-arm64-signed) - dropped in as `\EFI\BOOT\BOOTAA64.EFI`; `loopback`, `iso9660`, `ntfs`, `ext2`, `linux`, `initrd`, `devicetree` are all built in, so no external `.mod` files are needed.
* [Debian installer](https://www.debian.org/devel/debian-installer/) - `hd-media` `vmlinuz` + `initrd.gz`; only the hd-media initrd carries `iso-scan` + `ntfs3`.
* [Linux `simple-framebuffer` binding](https://www.kernel.org/doc/Documentation/devicetree/bindings/display/simple-framebuffer.yaml) - describes the DT node used above.
* [libfdt / dtc](https://git.kernel.org/pub/scm/utils/dtc/dtc.git) - FDT layout used while writing the DT patcher (a ~200 line Python one, no dtc on the box).

Device info / panel tables below were collected from the stock firmware dumps of this exact
`dandelion` (`MT6765`, 2/3 GB, 720x1600) - thanks to whoever uploaded them =)


### Feedback:<br>
EMAIL: [emilermekov@national.shitposting.agency](mailto:emilermekov@national.shitposting.agency)<br>
[Telegram](https://t.me/thiscoolworld)<br>



## Some useful info

Panels:<br>

|TDDI|Panel|
|--------------|--------------|
|FT8006S rev. AB/AC|BOE + Helitai|
|ICNL9911C|BOE + Tianma/XinLi|
|NT36525B|BOE + Tianma/XinLi|
|ILI9882N|XinLi|


Address list:
|Name|Address|
|--------|----------|
|WDT|0x10007000|
|MSDC0|0x11230000|
|MSDC1|0x11240000|
|GPIO|0x10005000|
|UART0|0x11002000|
|FB|0x7EC50000|
|GICD|0x0C000000|
|GICR|0x0C100000|
