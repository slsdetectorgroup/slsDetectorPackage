.. _Acquisition Parameters:

Acquisition Parameters
======================

.. contents::
   :local:
   :depth: 2
   :backlinks: top

This page describes how to start and stop an acquisition, and the parameters that define *how many* images are taken and *when*. 

The first sections apply to all detectors. Additional parameters and differences for each detector are listed in :ref:`Detector Specific Acquisition Parameters`.

.. note ::

  For detector specific limits (minimum exposure time, dead time, maximum frame rate etc.), refer to the `detector documentation <https://www.psi.ch/en/detectors/documentation>`__.


.. _Acquisition Commands:

Acquisition Control
-------------------

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - **sls_detector_acquire**
     - Runs one complete acquisition and returns only when it is done. It also handles the receiver, if one is configured.

       See :ref:`acquire vs start`.
   * - **start**
     - Starts the detector only and returns immediately. The detector status changes to *running* or *waiting* and goes back to *idle* by itself at the end of the acquisition. Therefore, **stop** is not needed unless to abort early.
       See :ref:`acquire vs start`.
   * - **stop**
     - Aborts the detector acquisition. When an acquisition is finished or aborted, the status changes to *idle* or *stopped*.

       To stop **sls_detector_acquire**, run **stop** in another terminal, or type q and press Enter in the same terminal.
   * - **status**
     - Gets the detector status: *idle*, *running*, *waiting* (for a trigger), *transmitting*, *stopped* or *error*.
   * - **trigger**
     - Sends a software trigger, used instead of a hardware trigger in trigger timing mode. [Eiger][Jungfrau][Moench][Mythen3]
   * - **blockingtrigger**
     - Same as **trigger**, but blocks until the frames for this trigger have been sent out. [Eiger][Jungfrau][Moench]
   * - **rx_start**
     - Starts the receiver listener and starts a new file index (if file writing enabled). Only needed with **start**, since **sls_detector_acquire** does it automatically.
   * - **rx_stop**
     - Stops the receiver listener. Only needed with **start**, since **sls_detector_acquire** does it automatically. Returns only after the receiver has processed all the frames sent out by the detector.
   * - **rx_status**
     - Gets the receiver listener status: *idle*, *running* or *transmitting*.
   * - **clearbusy**
     - If **sls_detector_acquire** was aborted (for example with Ctrl+C), clears the *acquiring* flag in shared memory, so that the next acquisition can be started.


.. _acquire vs start:

sls_detector_acquire vs start
-------------------------------

.. list-table::
   :header-rows: 1
   :class: centered-header
   :widths: 20 40 40

   * - **Command**
     - **sls_detector_acquire**
     - **start**
   * - **What it does**
     - Runs the whole acquisition, including the receiver listener.
     - Starts the detector acquisition only.
   * - **When it returns**
     - Blocking:

       When the acquisition is finished 
       
     - Non-blocking:
     
       Immediately 
   * - **When to use**
     - For normal measurements.
     - | When detector must be started without blocking.
     
       Examples:

       - scripts that do other work during the acquisition.
       - multiple acquisitions in a single file.




Steps for **sls_detector_acquire**
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

  #. Sets the *acquiring* flag in shared memory. This prevernts another **sls_detector_acquire** to the same detector (for eg. from another terminal or process).
  #. Starts the receiver listener. (if receiver configured).
  #. Starts the detector acquisition.
  #. Waits until the detector has finished (blocking). Progress is printed meanwhile.
  #. Stops the receiver listener (if receiver configured).
  #. Increments the file index in the receiver (only if file writing is enabled), so that the next acquisition does not overwrite the files.
  #. Resets the *acquiring* flag.

.. note about **sls_detector_acquire**::
  
    If the acquisition is aborted (for example with Ctrl+C), the *acquiring* flag is not reset. The next **sls_detector_acquire** will fail with an error. Use **clearbusy** to reset the flag.

    During the acquisition, any commands to the control server of the detector (where most commands go to) are blocked until the acquisition has finished. Only a few commands go to the stop server of the detector for this reason, for example **stop**, **status**, **temp_fpga** and **reg**.


Steps for **start**
^^^^^^^^^^^^^^^^^^^^

With **start**, these steps have to be done manually:

.. code-block:: bash

    # equivalent of sls_detector_acquire, with a receiver
    sls_detector_put rx_start
    sls_detector_put start
    # poll until status is idle (or stopped). 
    # `stop` is not needed for a normal acquisition (not aborted early)
    sls_detector_get status
    sls_detector_put rx_stop
    # only if file writing is enabled
    sls_detector_put findex <next index>





Acquisition Settings
--------------------

.. list-table::
   :header-rows: 1
   :widths: 18 82

   * - Command
     - Description
   * - **timing**
     - Timing mode. Decides what starts the acquisition, each frame or series of frames, and what defines the exposure.
     
       See :ref:`Timing Modes` and use **timinglist** to get the timing modes available for the connected detector.
   * - **frames**
     - Number of frames per acquisition. In a mode with external triggers, it is the number of frames *per trigger*. Cannot be set for a single module.
   * - **triggers**
     - Number of triggers per acquisition. Only used in modes with external triggers (or software triggers). In auto timing, it is ignored. Cannot be set for a single module.
   * - **exptime**
     - Exposure time of each frame. Ignored in gating modes, where the external gate signal defines the exposure.
   * - **period**
     - Time from the start of one frame to the start of the next, within one series of frames. It includes the exposure time and the dead time of the detector.
   * - **delay**
     - Delay after the trigger before the first frame starts. Only used with external triggers. [Jungfrau][Moench][Mythen3][Gotthard2]

All time commands accept an optional unit (ns, us, ms, s).

.. code-block:: bash

    sls_detector_put exptime 10 us
    sls_detector_put period 1ms
    sls_detector_get exptime ms

The total number of images in one acquisition is::

    #images = #frames x #triggers

except for some detector specific modes, for example Gotthard2 bursts and Jungfrau additional storage cells (see :ref:`Detector Specific Acquisition Parameters`).

During an acquisition, **framesl**, **triggersl**, **delayl** and **periodl** give the number of frames and triggers left, and the delay and period left. [Jungfrau][Moench][Mythen3][Gotthard2]


Exposure Time, Period and Dead Time
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Every detector needs some time between the end of one exposure and the start of the next one (readout, reset etc.). This is the dead time. So, the period must be at least::

    period >= exptime + dead time

The dead time depends on the detector, the firmware version and some settings (for example readout speed or dynamic range).

.. note ::

    For most detectors, the software does not check this limit. If the period is set shorter than possible, the exposure time has priority and the frames are taken at the fastest possible rate, which means the real period is longer than the period set. The real period can be checked from the timestamp in the image header or from the resulting frame rate.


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

The detector runs on its internal clock. The acquisition starts with **sls_detector_acquire** (or **start**) and takes **frames** frames, each with **exptime** exposure time and one every **period**. The detector returns to idle at the end of the acquisition.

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

After the acquisition is started, the detector waits for an external trigger (status: *waiting*). The external trigger only starts a series of frames. It does **not** define the exposure time or the period: these still come from **exptime** and **period**.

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

Example with a burst of frames per trigger: with frames 5, triggers 3, exptime 2us and period 2ms, the detector waits for the first trigger after the acquisition is started. Each trigger starts a series of 5 frames, each with 2 us exposure and 2 ms period. After each series, it waits for the next trigger. After the 3rd series (15 images), the acquisition ends and the detector returns to idle.

.. note ::

    * A trigger that comes while the detector is still busy with the previous series is ignored. So, the time between triggers must be longer than **delay** + **frames** x **period** (or **delay** + **exptime** + dead time for one frame per trigger). If the trigger rate is even slightly too high, every second trigger is lost.
    * delay 0 does not mean that the exposure starts exactly at the trigger edge. There is a small fixed latency, since the trigger is synchronized to the internal clock of the detector.
    * Instead of a hardware trigger, a software trigger can be sent with the **trigger** command (see :ref:`Acquisition Commands`).


gating
^^^^^^

[Eiger][Mythen3] The exposure is defined by an external gate signal: the detector counts while the gate is active. **exptime** is not used.


burst_trigger
^^^^^^^^^^^^^

[Eiger] One external trigger starts the whole acquisition. The frames are then taken with the internal **exptime** and **period**, as in auto mode.


trigger_gating
^^^^^^^^^^^^^^

[Mythen3] An external trigger starts each frame and an external gate signal defines the exposure.


.. _Detector Specific Acquisition Parameters:

Detector Specific Acquisition Settings
--------------------------------------

Eiger
^^^^^

**Timing modes:** auto, trigger, gating, burst_trigger

The detector only uses the total number of images, **frames** x **triggers**. The difference between frames and triggers does not matter to the detector itself.

* **trigger**: each trigger starts one image with **exptime** exposure time. Typically, frames is set to 1 and **triggers** to the number of images.
* **burst_trigger**: one trigger starts all **frames** x **triggers** images, which are then taken with the internal **exptime** and **period**.
* **gating**: each image starts and stops with the external signal. **exptime** is ignored.
* **delay** is not available.
* A software **trigger** fails with an error if the detector is not yet ready for the next trigger.

**Additional parameters:**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - **subexptime**
     - Exposure time of a sub frame in 32 bit mode (**dr** 32). Each frame is then made of several sub frames, which are summed up. **exptime** is still the total exposure time of the frame.
   * - **subdeadtime**
     - Dead time between sub frames in 32 bit mode. Sub frame period = **subexptime** + **subdeadtime**.
   * - **measuredperiod**
     - Measured period between the last two frames (needs at least 2 frames).
   * - **measuredsubperiod**
     - Measured period between the last two sub frames.


Jungfrau and Moench
^^^^^^^^^^^^^^^^^^^

**Timing modes:** auto, trigger

* The trigger mode works exactly as described in :ref:`Timing Modes` (trigger): the trigger only starts a series of **frames** frames after **delay**. It is not a gated mode.
* The dead time is the same in auto and trigger mode.
* In auto mode, there is no software limit on the period. If it is shorter than exptime + dead time, the exposure time has priority and the real period is longer.
* In trigger mode, if the trigger rate is higher than 1 / (**delay** + **exptime** + dead time) for one frame per trigger, every second trigger is lost.

**Additional parameters (Jungfrau only):**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - **extrastoragecells**
     - Number of additional storage cells (0-15, default 0). Only for chip v1.0, advanced users. With n additional storage cells, every frame (or trigger) takes a burst of n + 1 images, one in each storage cell, which are read out afterwards. So::

           #images = #frames x #triggers x (#extrastoragecells + 1)

       The dead time in this burst mode is different from normal mode.
   * - **storagecell_start**
     - Storage cell that stores the first image of the series. Advanced.
   * - **storagecell_delay**
     - Additional delay between 2 consecutive exposures in burst mode (storage cells). Only for chip v1.0. Advanced.


Mythen3
^^^^^^^

**Timing modes:** auto, trigger, gating, trigger_gating

Mythen3 has 3 counters, each with its own gate signal. The timing mode decides where the frame start and the gates come from:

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

* In a multi-module system, only the master module can run in auto mode. The other modules are set to trigger mode and are triggered by the master.
* In parallel readout mode (**parallel** 1), if **exptime** is too short, the acquisition ends with status *error* and takes fewer frames than expected.

**Additional parameters:**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - **exptime1**, **exptime2**, **exptime3**
     - Exposure time of each gate, with internal gating (auto and trigger). **exptime** sets all 3 at once.
   * - **gatedelay**, **gatedelay1**, **gatedelay2**, **gatedelay3**
     - Delay of all or each gate, with internal gating (auto and trigger).
   * - **gates**
     - Number of external gate signals per frame, with external gating (gating and trigger_gating). **exptime** is then ignored.
   * - **extsig**
     - Configures the external signals (trigger edge, polarity inversion).


Gotthard2
^^^^^^^^^

**Timing modes:** auto, trigger

Gotthard2 also has a burst mode, set with the **burstmode** command: *burst_internal* (default), *burst_external*, *cw_internal* or *cw_external*. *cw* is continuous mode. The burst mode changes how **frames**, **triggers** and **period** are used (internal and external variants behave the same here):

.. list-table::
   :header-rows: 1

   * - Burst mode
     - Timing mode
     - Behaviour
     - #images
   * - burst
     - auto
     - **bursts** bursts, one every **burstperiod**. Each burst has **frames** frames, one every **period**.
     - frames x bursts
   * - burst
     - trigger
     - Each trigger starts one burst of **frames** frames.
     - frames x triggers
   * - continuous
     - auto
     - Same as auto mode above: **frames** frames, one every **period**.
     - frames
   * - continuous
     - trigger
     - Each trigger takes one frame. **frames** and **period** are ignored.
     - triggers

**Additional parameters:**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - **burstmode**
     - *burst_internal* (default), *burst_external*, *cw_internal* or *cw_external* (see table above).
   * - **bursts**
     - Number of bursts per acquisition. Only in burst mode with auto timing. The maximum number of frames per burst is 2720.
   * - **burstperiod**
     - Period between 2 bursts. Only in burst mode with auto timing.
   * - **burstsl**
     - Number of bursts left during an acquisition. Only in burst mode with auto timing.
   * - **timingsource**
     - Internal (crystal) or external (system) timing source.
