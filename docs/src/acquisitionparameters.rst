.. _Acquisition Parameters:

Acquisition Parameters
======================

This page describes the commands that define *how many* images are taken and *when*: number of frames and triggers, exposure time, period, delay and the timing mode. It is a general overview. For detector specific limits (minimum exposure time, dead time, maximum frame rate etc.), refer to the `detector documentation <https://www.psi.ch/en/detectors/documentation>`__.

.. note ::

    Chip Test Board and Xilinx Chip Test Board are not covered here.


Overview of Commands
--------------------

.. list-table::
   :header-rows: 1
   :widths: 18 82

   * - Command
     - Description
   * - **timing**
     - Timing mode. Decides what starts the acquisition, each frame or series of frames, and what defines the exposure (see :ref:`Timing Modes`). Use **timinglist** to get the timing modes available for the connected detector.
   * - **frames**
     - Number of frames per acquisition. In a mode with external triggers, it is the number of frames *per trigger*. It cannot be set for a single module.
   * - **triggers**
     - Number of triggers per acquisition. Only used in modes with external triggers. In auto timing, it is ignored.
   * - **exptime**
     - Exposure time of each frame. Ignored in gating modes, where the external gate signal defines the exposure.
   * - **period**
     - Time from the start of one frame to the start of the next, within one series of frames. It includes the exposure time and the dead time of the detector.
   * - **delay**
     - Delay after the trigger before the first frame starts. Only used with external triggers. [Jungfrau][Moench][Mythen3][Gotthard2]
   * - **trigger**
     - Sends a software trigger to the detector instead of a hardware trigger. [Eiger][Jungfrau][Moench][Mythen3]
   * - **start**, **stop**, **status**
     - Start or stop the detector and read its status. **sls_detector_acquire** also starts the receiver and blocks until the acquisition is done.

All time commands accept an optional unit (ns, us, ms, s).

.. code-block:: bash

    sls_detector_put exptime 10 us
    sls_detector_put period 1ms
    sls_detector_get exptime ms

The total number of images in one acquisition is::

    #images = #frames x #triggers

with the detector specific exceptions listed further below (Gotthard2 bursts, Jungfrau additional storage cells).


Exposure Time, Period and Dead Time
-----------------------------------

Every detector needs some time between the end of one exposure and the start of the next one (readout, reset etc.). This is the dead time. So, the period must be at least::

    period >= exptime + dead time

The dead time depends on the detector, the firmware version and some settings (for example readout speed or dynamic range).

.. note ::

    For most detectors, the software does not check this limit. If the period is set shorter than possible, the exposure time has priority and the frames are taken at the fastest possible rate, which means the real period is longer than the period set. The real period can be checked from the timestamp in the image header or from the resulting frame rate.

Advanced timing commands, for example the Eiger sub frame commands (**subexptime**, **subdeadtime**) or the Mythen3 gate commands (**exptime1**, **gatedelay1** etc.), are described in the detector specific sections below.


.. _Timing Modes:

Timing Modes
------------

The timing mode is set with the **timing** command. Not every detector supports every mode.

.. list-table::
   :header-rows: 1
   :widths: 20 12 12 12 12

   * - Timing mode
     - Eiger
     - Jungfrau, Moench
     - Mythen3
     - Gotthard2
   * - auto
     - x
     - x
     - x
     - x
   * - trigger
     - x
     - x
     - x
     - x
   * - gating
     - x
     -
     - x
     -
   * - burst_trigger
     - x
     -
     -
     -
   * - trigger_gating
     -
     -
     - x
     -

.. code-block:: bash

    # list the timing modes of this detector
    sls_detector_get timinglist

    # set timing mode
    sls_detector_put timing trigger


auto
^^^^

The detector runs on its internal clock. The acquisition starts with the software start command (or **sls_detector_acquire**) and takes **frames** frames, each with **exptime** exposure time and one every **period**. The detector returns to idle at the end of the acquisition.

* Parameters used: **frames**, **exptime**, **period**
* Parameters ignored: **triggers**, **delay**

.. code-block:: bash

    sls_detector_put timing auto
    sls_detector_put frames 1000
    sls_detector_put exptime 10us
    sls_detector_put period 1ms
    sls_detector_acquire


trigger
^^^^^^^

After the start command, the detector waits for an external trigger (status: *waiting*). The external trigger only starts a series of frames. It does **not** define the exposure time or the period: these still come from **exptime** and **period**.

For every trigger:

#. The trigger starts the **delay** counter.
#. When the delay is over, the first of **frames** frames starts, with **exptime** exposure time.
#. The next frame starts one **period** later, and so on until **frames** frames have been taken.
#. The detector goes back to waiting for the next trigger, and the number of triggers left goes down by one.

The acquisition ends after **triggers** triggers, with **frames** x **triggers** images in total.

* Parameters used: **frames** (per trigger), **triggers**, **exptime**, **period** (only if frames > 1), **delay**

.. tip ::

    This allows a burst of images for each trigger, but the most common use is simpler: one image per trigger.

    .. code-block:: bash

        sls_detector_put timing trigger
        # one frame per trigger, so period does not matter
        sls_detector_put frames 1
        # number of images
        sls_detector_put triggers 1000
        sls_detector_put exptime 10us
        # moves the exposure window in time relative to the trigger
        sls_detector_put delay 0
        sls_detector_acquire

Example with a burst of frames per trigger: with frames 5, triggers 3, exptime 2us and period 2ms, the detector waits for the first trigger after the start command. Each trigger starts a series of 5 frames, each with 2 us exposure and 2 ms period. After each series, it waits for the next trigger. After the 3rd series (15 images), the acquisition ends and the detector returns to idle.

.. note ::

    * A trigger that comes while the detector is still busy with the previous series is ignored. So, the time between triggers must be longer than **delay** + **frames** x **period** (or **delay** + **exptime** + dead time for one frame per trigger). If the trigger rate is even slightly too high, every second trigger is lost.
    * delay 0 does not mean that the exposure starts exactly at the trigger edge. There is a small fixed latency, since the trigger is synchronized to the internal clock of the detector.
    * Instead of a hardware trigger, a software trigger can be sent with the **trigger** command [Eiger][Jungfrau][Moench][Mythen3].
    * **framesl**, **triggersl**, **delayl** and **periodl** give the number of frames, triggers and the time left during an acquisition.


gating
^^^^^^

The exposure is defined by an external gate signal: the detector counts while the gate is active. **exptime** is not used. [Eiger][Mythen3]

See the detector specific sections below for details.


burst_trigger
^^^^^^^^^^^^^

[Eiger] One external trigger starts the whole acquisition. The frames are then taken with the internal **exptime** and **period**, as in auto mode.


trigger_gating
^^^^^^^^^^^^^^

[Mythen3] An external trigger starts each frame and an external gate signal defines the exposure. See :ref:`Acquisition Parameters Mythen3`.


Detector Specific Notes
-----------------------

Eiger
^^^^^

* Timing modes: auto, trigger, gating, burst_trigger.
* **trigger**: each trigger starts an exposure of **exptime**. Typically, frames is set to 1 and **triggers** to the number of images.
* **burst_trigger**: one trigger starts the whole series of images, which are then taken with the internal **exptime** and **period**.
* **gating**: the exposure starts and stops with the external signal. **exptime** is ignored.
* **delay** is not available.
* In 32 bit mode (**dr** 32), each frame is made of sub frames that are summed up. The sub frame exposure time and dead time are set with **subexptime** and **subdeadtime**. **exptime** is still the total exposure time of the frame.
* **measuredperiod** and **measuredsubperiod** give the measured period between the last two frames or sub frames.


Jungfrau and Moench
^^^^^^^^^^^^^^^^^^^

* Timing modes: auto, trigger.
* The trigger mode works exactly as described in :ref:`Timing Modes` (trigger): the trigger only starts a series of **frames** frames after **delay**. It is not a gated mode.
* The dead time is the same in auto and trigger mode.
* In auto mode, there is no software limit on the period. If it is shorter than exptime + dead time, the exposure time has priority and the real period is longer.
* In trigger mode, if the trigger rate is higher than 1 / (**delay** + **exptime** + dead time) for one frame per trigger, every second trigger is lost.
* [Jungfrau] Burst mode with storage cells (chip v1.0 only, advanced): with **extrastoragecells** set to n, every frame stores n + 1 images. The number of images is then **frames** x **triggers** x (n + 1). The dead time in burst mode is different from normal mode. See also **storagecell_start** and **storagecell_delay**.


.. _Acquisition Parameters Mythen3:

Mythen3
^^^^^^^

* Timing modes: auto, trigger, gating, trigger_gating.
* Mythen3 has 3 counters, each with its own gate signal. The timing modes decide where the trigger and the gates come from:

  .. list-table::
     :header-rows: 1

     * - Timing mode
       - Frame start
       - Gate (exposure)
     * - auto
       - internal
       - internal
     * - trigger
       - external trigger
       - internal
     * - gating
       - internal
       - external gate
     * - trigger_gating
       - external trigger
       - external gate

* With internal gating (auto and trigger), **exptime** sets the exposure time of all 3 gates. Use **exptime1**, **exptime2**, **exptime3** to set them individually, and **gatedelay**, **gatedelay1**, **gatedelay2**, **gatedelay3** for the delay of the gates.
* With external gating (gating and trigger_gating), **gates** sets the number of external gate signals per frame. **exptime** is ignored.
* **extsig** configures the external signals (trigger edge, polarity inversion).
* In a multi-module system, only the master module can run in auto mode. The other modules are set to trigger mode and are triggered by the master.


Gotthard2
^^^^^^^^^

* Timing modes: auto, trigger.
* Gotthard2 also has a burst mode, set with the **burstmode** command: *burst_internal* (default), *burst_external*, *cw_internal* or *cw_external*. *cw* is continuous mode.
* Burst mode:

  * In auto timing, the acquisition consists of **bursts** bursts, one every **burstperiod**. Each burst has **frames** frames, each with **exptime** exposure time, one every **period**. So, #images = **frames** x **bursts**.
  * In trigger timing, each trigger starts one burst of **frames** frames. So, #images = **frames** x **triggers**.
  * The maximum number of frames per burst is 2720.

* Continuous mode:

  * In auto timing, it behaves like the auto mode described above (**frames**, **exptime**, **period**).
  * In trigger timing, each trigger takes one frame. So, #images = **triggers**.

* **timingsource** selects the internal (crystal) or external (system) timing source.
