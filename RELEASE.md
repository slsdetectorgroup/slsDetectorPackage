SLS Detector Package Minor Release 10.1.0 released on 2026-12-22
================================================================

This document describes the differences between v10.1.0 and v10.0.1

**Table of Contents**

- [1 Build and Dependencies](#1-build-and-dependencies)
- [2 Documentation](#2-documentation)
  - [2.1 New Features](#21-new-features)
- [3 Detector Server](#3-detector-server)
  - [3.1 Bug Fixes](#31-bug-fixes)
  - [3.2 Changed Features](#32-changed-features)
  - [3.3 New Features](#33-new-features)
- [4 Client](#4-client)
  - [4.1 Bug Fixes](#41-bug-fixes)
  - [4.2 Changed Features](#42-changed-features)
  - [4.3 New Features](#43-new-features)
- [5 Receiver](#5-receiver)
  - [5.1 Bug Fixes](#51-bug-fixes)
  - [5.2 Changed Features](#52-changed-features)
  - [5.3 New Features](#53-new-features)
- [6 Gui](#6-gui)
  - [6.1 Changed Features](#61-changed-features)
- [7 Calibration](#7-calibration)
  - [7.1 Changed Features](#71-changed-features)
  - [7.2 New Features](#72-new-features)
- [8 Version Compatibility](#8-version-compatibility)
  - [8.1 Detector Kernel](#81-detector-kernel)
  - [8.2 Detector Firmware](#82-detector-firmware)
  - [8.3 Detector Server](#83-detector-server)
  - [8.4 Receiver](#84-receiver)
- [9 Help](#9-help)
  - [9.1 Download](#91-download)
  - [9.2 Documentation](#92-documentation)
  - [9.3 Support](#93-support)


<br>


## 1 Build and Dependencies

- Shared libraries:<br>
  - Building shared libraries is disabled by default, as the executables are linked against the static SLS libraries. To build the `libSls*.so` libraries for dynamic linking, enable them by passing `-DSLS_BUILD_SHARED_LIBRARIES=ON` to CMake.

- libzmq:
  - Bundled: Upgraded the bundled libzmq to 4.3.5 to address segmentation faults on platforms using the x86-64-v3 architecture.
  - System: Added the `SLS_USE_SYSTEM_ZMQ` CMake option (default `OFF`) to use the host system's libzmq instead of the bundled version.

- Replaced direct linking against `pthread` with CMake's portable `Threads::Threads` target and propagated it through `slsSupportStatic`/`slsSupportShared` to dependent targets.

- `Python`
  - Added conda pkgs and PyPI wheels for `python 3.15`
  - Updated minimum build requirement for `scikit-build-core` to v1.1 in pyproject.toml.
  - Bundled: Upgraded the bundled pybind11 to 3.0.4 as cmake < 3.10 generally no longer supported for newer cmake versions 

- `slsDetectorGui`: Removed unnecessary GUI build dependencies:
  - `libexpat` (eg. `expat-devel` on RHEL).
  - `tar` and `bzip2`, as `qwt` is now extracted using CMake's bundled tools instead.

<br>

## 2 Documentation

### 2.1 New Features
 
- Added a new **Acquisition Parameters** page under **Getting Started** describing:
  - acquisition control commands, 
  - comparison of sls_detector_acquire vs start, 
  - the common acquisition parameters, 
  - the timing modes, 
  - and detector specific settings.

<br>

## 3 Detector Server

### 3.1 Bug Fixes

**Mythen3**
  -  `kernelversion`, `updatekernelversion`<br> 
  As latest kernel not required, minimum kernel version required downgraded to `Mon Jan 18 14:24:30 CET 2021`.

  - Logging on the server:
    - Removed excessive debug printing speeding up setting trimval.
    - Fixed info about bad channel when setting trimbits.

**Jungfrau**
- Maximum loops in `pedestalmode`:<br>
  Fixed a software limitation that restricted the maximum number of loops in pedestal mode to 8 bits, despite firmware v9.1.0 supporting 16-bit values.


### 3.2 Changed Features

**All**
- All servers are compiled with `-O2` optimization level
  
**Eiger**
- Setting ``vthreshold`` dac directly sets settings to undefined

**Jungfrau**
- Chip v1.0 and v1.1:<br>
  - `chipversion`: The server now accepts string format chipversion in `config_jungfrau.txt` but is backward compatible with the int format from previous versions.
  - `collectionmode`: Electron collection mode also resets and bypass cds.
  - `filterresistor`: Default changed to the lower one.
  - `autocompdisable`: Previously, disabled upon detector power-on. Now, disabled already at every detector server start-up.
  - `compdisabletime`: Default changed [Chip v1.0: 5us, Chip v1.1: 2 us].
  - ASIC DS timer (Chip v1.1):<br>
    Previously, this was fixed to 0xff. Changing filter resistor now updates the ASIC DS timer [low res: 0x1f, high res:0x5f].

**Mythen3**
- `powerchip`:<br>
  Adds a 50ms wait for the chip after power-on at start up of detector-server.
  
**Gotthard2**
- `powerchip`:<br>
  Same as [Mythen3](#32-changed-features).

### 3.3 New Features

**Jungfrau**
- Added Chip v1.2 Features:
  - Enable reset step reduction
  - Same features as Chip v1.1, but does not have `filtercells`.
  - Different default dac values for G0 and G1.
  - `extrastoragecells` disabled temporarily.
  
  - High Dynamic Range:<br>
    One can enable HDR in synchrotron or FEL mode. 
    Disabled by default and only synchrotron values are set up. 
    FEL mode can only be used with chip version 'v1.2 HDR'.
    - Command: `hdr`
    - C++ API: `set/getHDR`
    - Enum: `operationMode`

 

<br>

## 4 Client


### 4.1 Bug Fixes

- Version comparison from v10.0.0<br>
  Fixed. Previously, lexicographic comparison on semantic version string was used (e.g. 9.0.0 > 10.0.0)

- `dacs` in `(python)`:<br>
  Fixed python error in setting dacs due to deprecated np.int.<br>
  dacs now return an int numpy array instead of a float array.

- [Mythen3] Command: `pattern` in `(python)`:<br>
  Now accepts `Pattern` objects directly, rather than being restricted to pattern files.

- [Eiger] `rx_roi` and `datastream` (Disabled Port) <br>
  Throws if user 
  - sets an ROI to a disabled port or 
  - disables a port that has a restrictive ROI (not complete detector).

- High water mark (`zmqhwm`, `rx_zmqhwm`):<br>
  Changing the high water mark now destroys and recreates the ZMQ sockets with the new value set at creation, instead of unbinding and rebinding them, which was unreliable on some systems. The ZMQ socket constructors also accept it directly. Getting `rx_zmqhwm` returns the value actually used by the socket.


### 4.2 Changed Features

- removed unused function `readDataFile`/`writeDataFile` from `file_utils.h`

- Error messages on TCP sockets explicitly state that it is a socket errno, returns the error number and duration of how long the faulty call took.

### 4.3 New Features

- Added following `(python)` commands. Previously, only exposed in the C++ API.
  - Command: `patternstart`, C++ API: `startPattern`
  - Command: `rx_roi`, C++ API: `setRxROI`
  - Command: `rx_clearroi`, C++ API: `clearRxROI`

- Added following commands:
  - Command: `include`, C++ API: `loadParameters`. 
    It is just an alias for `parameters` command.



<br>

## 5 Receiver 

### 5.1 Bug Fixes

- Partial Readout Mode (`readnrows`):
  - Fixed `rx_framescaught`. Previously, always reporting 0.
  - Fixed frame capturing with `rx_discardpolicy` set to discard partial frames, **which** previously caused all frames to be discarded.

- `fwrite` and `numinterfaces`<br>
  Fixed an issue where changing the number of UDP interfaces caused the file write setting to be lost.

- `rx_roi`: Fixed an issue where entire ports outside the ROI were also being written.

- Automatically resolve trailing ``/`` in user given filepaths `fpath`.

- [Mythen3] [Eiger] `threshold` metadata:<br>
  Field "Threshold Energies" in master file is also now updated to unknown (`-1`) when setting dacs directly including `vthreshold`, load custom trimbits or set trimbits etc. 

- HDF5<br>
  Fixed potential deadlock if HDF5 creation throws 

- [Jungfrau][Moench][Gotthard2] numinterfaces:
  Setting numinterfaces to 2 sets the default second udp port (udp_dstport + 1) on the detector. This port was not passed to the receiver, which kept listening on the old port. The receiver is now updated as well.

- High water mark (`rx_zmqhwm`):<br>
  See [Client Bug Fixes](#41-bug-fixes).

- Arping (`rx_arping`):<br>
  - Fixed zmq socket bind error ("Could not bind socket") when the receiver zmq socket was recreated after arping was enabled, eg. starting `slsDetectorGui` or setting `rx_zmqhwm`, `rx_zmqport` or `rx_zmqstream`. Previously, the arping process kept the receiver's sockets open if arping was enabled after `rx_zmqstream`.
  - Fixed misleading error message "No child processes" when enabling arping. The actual arping error is now shown, eg. `Interface "lo" is not ARPable`.


### 5.2 Changed Features

- [Mythen3] [Eiger] `threshold`:<br>
  Can be set up during an acquisition to update metadata. 

### 5.3 New Features

- Stream Dummy Header:<br>
  Thanks to @lrlunin!<br>
  One can stream out the dummy header from the receiver at any time. This allows pre-configuring zmq processing before acquisition begins. The dummy header does not include the detector header at this point.  

  - Command: `rx_streamdummyheader`
  - C++/python API: `streamRxDummyHeader`  


<br>

## 6 Gui

### 6.1 Changed Features

- Zoom:<br>
  Preserve the aspect ratio for new acquisitions instead of resetting the zoom level each time.

<br>

## 7 Calibration

### 7.1 Changed Features

- <mark>#1364, "Jungfrau 1M root display support": changes the existing ROOT online display (onlinedisp_zmq.cpp/.h, Makefile.zmqrootdisp) so it supports 2 modules in a 1M configuration. </mark>


### 7.2 New Features

- `jf_online_display_gui`:<br>
  Jungfrau online display GUI with gating and virtual photon counting.<br>
  Further notes in `slsDetectorCalibration/jungfrauExecutables/jf_online_display_gui/NOTES.md`


<br> 

## 8 Version Compatibility

### 8.1 Detector Kernel

**Version**

| Detector  | Kernel                        |
| --------- | ----------------------------- |
| Jungfrau  | Fri Oct 29 00:00:00 2021 *    |
| Moench    | Fri Oct 29 00:00:00 2021 *    |
| Mythen3   | Mon Jan 18 14:24:30 CET 2021  |
| Gotthard2 | Mon May 10 18:00:21 CEST 2021 |
| Eiger     | Thu Oct 13 14:51:04 CEST 2016 |

\* Older ones will work, but might have issues with programming firmware via the package.

**Upgrade**

| Detector | Upgrade via |
| -------- | ----------- |
| Eiger    | bit files   |
| Others   | command     |

Commands: `updatekernel`, `kernelversion`

Instructions available at
- https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/commandline.html
- https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/detector.html
- https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/pydetector.html

<br>

### 8.2 Detector Firmware

**Version**

| Detector  | Firmware Date | Version       | Updated in |
| --------- | ------------- | ------------- | ---------- |
| Eiger     | 02.10.2023    | v32           | 7.0.3      |
| Jungfrau  | 14.08.2026    | v1.7, HW v1.0 | 10.1.0     |
| Jungfrau  | 13.08.2026    | v2.7, HW v2.0 | 10.1.0     |
| Mythen3   | 13.11.2024    | v2.0          | 9.0.0      |
| Gotthard2 | 03.10.2024    | v1.0          | 9.0.0      |
| Moench    | 26.10.2023    | v2.0          | 8.0.2      |

> [!NOTE]
> Moench Bug Fix Firmware release 10.1.0:
> - The firmware version v0.3.3 fixes partial readout. 
> - However, the previous firmware (v0.3.2, 26.10.23) is still compatible with this version (from >= v8.0.2)


**Upgrade**

The following can be upgraded remotely:

| Detector  | Upgrade via      |
| --------- | ---------------- |
| Eiger     | bit files        |
| Jungfrau  | command `<.pof>` |
| Mythen3   | command `<.rbf>` |
| Gotthard2 | command `<.rbf>` |
| Moench    | command `<.pof>` |

Except Eiger,

- upgrade
    - Using command `programfpga` or
- update both detector server and firmware simultaneously
    - Using command `update`

Instructions available at
- https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/firmware.html

<br>

### 8.3 Detector Server

**Version**

| Detector  | Version | Min. Client for New Server Feature Support |
| --------- | ------- | ------------------------------------------ |
| Eiger     | 10.1.0  | 10.0.0                                     |
| Jungfrau  | 10.1.0  | 10.1.0                                     |
| Mythen3   | 10.1.0  | 10.0.0                                     |
| Gotthard2 | 10.1.0  | 10.0.0                                     |
| Moench    | 10.1.0  | 10.0.0                                     |

> [!NOTE]
> - Any 10.x.x client works with these servers.
> - New server features need at least the client version in the last column.
> - Updating to the latest client is still recommended, since it can include its own fixes.

**Upgrade**

From v6.1.0 (without tftp):

- update only detector server
    - Using command `updatedetectorserver`
- update both detector server and firmware simultaneously
    - Using command `update`

Instructions available at
- https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/serverupgrade.html

<br>

### 8.4 Receiver

**Version**

| Receiver Version | Min. Client for New Receiver Feature Support |
| ---------------- | -------------------------------------------- |
| 10.1.0           | 10.1.0                                       |


<br>

## 9 Help

### 9.1 Download

- **The Source Code:**
    - https://github.com/slsdetectorgroup/slsDetectorPackage
- **RPM Packages:**
    - https://gitea.psi.ch/detectors/-/packages

### 9.2 Documentation

- **Installation:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/installation.html
- **Quick Start Guide:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/quick_start_guide.html
- **Firmware Upgrade:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/firmware.html
- **Detector Server upgrade:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/serverupgrade.html
- **Detector Simulators:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/virtualserver.html
- **Consuming slsDetectorPackage:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/consuming.html
- **Software Architecture:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/softwarearchitecture.html
- **Setup Parameters:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/configcommands.html
- **Acquisition Parameters:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/acquisitionparameters.html
- **Image Size and Output Characteristics:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/dataformat.html
- **API Examples:**
    - https://github.com/slsdetectorgroup/api-examples
- **Command Line Documentation:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/commandline.html
- **C++ API Documentation:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/detector.html
- **C++ API Example:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/examples.html#
- **Python API Documentation:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/pygettingstarted.html
- **Python API Example:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/pyexamples.html
- **Receivers (including custom receiver):**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/receivers.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/slsreceiver.html
- **Detector UDP Header:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/udpheader.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/udpdetspec.html
- **Output Data:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/dataformat.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/fileformat.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/slsreceiverheaderformat.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/masterfileattributes.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/binaryfileformat.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/hdf5fileformat.html
- **slsReceiver Zmq Format:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/slsreceiver.html#zmq-json-header-format
- **TroubleShooting:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/troubleshooting.html
    - https://slsdetectorgroup.github.io/slsDetectorPackage/10.1.0/troubleshooting.html#receiver-pc-tuning-options
- **Further Documentation:**
    - https://www.psi.ch/en/detectors/documentation
- **Info on Releases:**
    - https://slsdetectorgroup.github.io/slsDetectorPackage/index.html

### 9.3 Support

- erik.frojdh@psi.ch
- dhanya.thattil@psi.ch
- alice.mazzoleni@psi.ch

