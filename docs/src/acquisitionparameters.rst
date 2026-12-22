.. _Acquisition Parameters:

Acquisition Parameters
======================

.. contents::
   :local:
   :depth: 2
   :backlinks: top

This page describes how to start and stop an acquisition, and the parameters that define *how many* images are taken and *when*. 

.. note ::

  For detector specific limits (minimum exposure time, dead time, maximum frame rate etc.), refer to the `detector documentation <https://www.psi.ch/en/detectors/documentation>`__.


.. _Acquisition Commands:

1. Acquisition Control
----------------------

This section covers the commands to control an acquisition, including starting and stopping the detector and the receiver (if configured).

**Starting an Acquisition**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - sls_detector_acquire
     - | Runs one complete acquisition and returns only when it is done. It also starts and stops the receiver listener and writer, if one is configured. Progress is printed. Also available as ``sls_detector_put acquire``.

       | For further details, see :ref:`here<acquire cycle>`.
       
       For when to use it, see :ref:`here<acquisition commands comparison>`.
   * - sls_detector_acquire_zmq
     - | Same as `sls_detector_acquire <commandline.html#term-acquire>`_, but also blocks until the acquisition data has been fully streamed to the client (if a receiver streams data back to the client over zmq). Mainly used for Moench with a post processor between the receiver and the client.

       | For further details, see :ref:`here<acquire zmq>`.

       For when to use it, see :ref:`here<acquisition commands comparison>`.
   * - `sls_detector_put start <commandline.html#term-start>`_
     - | Starts only the detector and returns immediately. The detector status changes to *running* or *waiting* and goes back to *idle* by itself at the end of the acquisition. Therefore, `stop command <commandline.html#term-stop>`_ is not needed unless to abort early.

       | For further details, see :ref:`here<acquire start stop>`.

       For when to use it, see :ref:`here<acquisition commands comparison>`.

**Supporting Commands**

These are run with ``sls_detector_put`` / ``sls_detector_get``, or ``sls_detector``, for example ``sls_detector_put stop`` or ``sls_detector_get status``. See `Command Execution <commandline.html#command-execution>`_ for details.

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - `stop <commandline.html#term-stop>`_
     - | Stops the detector acquisition. When an acquisition is finished or aborted, the status of the detector changes to *idle* or *stopped*.

       | If a receiver is configured with `sls_detector_acquire <commandline.html#term-acquire>`_, stopping the detector triggers the receiver to stop next, completing the acquisition.

       See :ref:`how to stop *sls_detector_acquire* <stop acquire>`.
   * - `status <commandline.html#term-status-running-error-transmitting-finished-waiting-idle>`_ 
     - Gets the detector status: *idle*, *running*, *waiting* (for a trigger), *transmitting*, *stopped* or *error*.
   * - `trigger <commandline.html#term-trigger>`_ 
     - | Sends a software trigger, used instead of a hardware trigger in trigger timing mode. [Eiger][Jungfrau][Moench][Mythen3]

       The trigger is sent over the network, so its latency is variable and not deterministic. Use a hardware trigger when precise timing is required. With synchronization enabled, all modules start together from the master; otherwise each module is triggered independently (see :ref:`Master Slaves Synchronization`).
   * - `blockingtrigger <commandline.html#term-blockingtrigger>`_ 
     - Same as `trigger <commandline.html#term-trigger>`_, but blocks until the frames for this trigger have been sent out. [Eiger][Jungfrau][Moench]
   * - `rx_start <commandline.html#term-rx_start>`_ 
     - Starts the receiver listener and starts a new file index (if file writing enabled). Only needed with `start <commandline.html#term-start>`_, since `sls_detector_acquire <commandline.html#term-acquire>`_ does it automatically.
   * - `rx_stop <commandline.html#term-rx_stop>`_ 
     - Stops the receiver listener. Only needed with `start <commandline.html#term-start>`_, since `sls_detector_acquire <commandline.html#term-acquire>`_ does it automatically. Returns only after the receiver has processed all the frames sent out by the detector.
   * - `rx_status <commandline.html#term-rx_status-running-idle-transmitting>`_ 
     - Gets the receiver listener status: *idle*, *running* or *transmitting*.
   * - `clearbusy <commandline.html#term-clearbusy>`_ 
     - If `sls_detector_acquire <commandline.html#term-acquire>`_ was aborted (for example with Ctrl+C), clears the *acquiring* flag in shared memory, so that the next acquisition can be started.


.. _acquisition commands comparison:

1.1 Comparison of Acquisition Commands
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. raw:: html

   <style>
   .rst-content table.docutils.centered-header td {
       vertical-align: top;
   }
   </style>

.. list-table::
   :header-rows: 1
   :class: centered-header
   :widths: 14 28 30 28

   * - **Command**
     - :ref:`sls_detector_acquire<acquire cycle>`
     - :ref:`sls_detector_acquire_zmq<acquire zmq>`
     - :ref:`start<acquire start stop>`
   * - **What it does**
     - Runs the whole acquisition, including the receiver listener.
     - Same as `sls_detector_acquire <commandline.html#term-acquire>`_, and also waits for the end of acquisition on the zmq streams to the client.
     - Starts the detector acquisition only.
   * - **When it returns**
     - Blocking:

       When the acquisition is finished

     - Blocking:

       When the acquisition is finished and the end of acquisition has arrived on the zmq streams

     - Non-blocking:

       Immediately
   * - **When to use**
     - For normal measurements.
     - Moench with a post processor between the receiver and the client.
     - | When detector must be started without blocking.

       Examples:

       - scripts that do other work during the acquisition.
       - multiple acquisitions in a single file.
   * - **How to abort**
     - One can either:

       - Type ‘q’ and press Enter in the same terminal, or
       - run `sls_detector_put stop <commandline.html#term-stop>`_ in another terminal.
     - run `sls_detector_put stop <commandline.html#term-stop>`_ in another terminal.
     - run `sls_detector_put stop <commandline.html#term-stop>`_ in same terminal as its not blocking.
   * - **How to see progress**
     - One can either:
      
       - see progress in % in the same terminal (number of frames processed by the receiver, if configured).
       - use :ref:`blocked commands` from another terminal to get progress.
     - use :ref:`blocked commands` from another terminal to get progress.
     - One can either:
      
       - use :ref:`blocked commands` from another terminal to get progress.    
       - poll receiver progress(if configured) using `sls_detector_get rx_status <commandline.html#term-rx_status-running-idle-transmitting>`_ and detector using `sls_detector_get rx_framescaught <commandline.html#term-rx_framescaught>`_.

.. _acquire cycle:

1.2 Acquisition Cycle with sls_detector_acquire
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. note ::

  The executable `sls_detector_acquire <commandline.html#term-acquire>`_ (also called with ``sls_detector_put acquire``) is a blocking command. It returns only when the detector acquisition is done and the receiver, if configured, has finished processing the frames from the detector.

The steps involved in `sls_detector_acquire <commandline.html#term-acquire>`_ are:

  #. Sets the *acquiring* flag in shared memory. This prevents another `sls_detector_acquire <commandline.html#term-acquire>`_ to the same detector (for example, from another terminal or process).
  #. Starts the receiver listener, if a receiver is configured (`sls_detector_put rx_start <commandline.html#term-rx_start>`_).
  #. Starts the detector acquisition (`sls_detector_put start <commandline.html#term-start>`_).
  #. Waits until the detector has finished (blocking), printing progress meanwhile (polls status using `sls_detector_get status <commandline.html#term-status-running-error-transmitting-finished-waiting-idle>`_).
  #. Stops the receiver listener, if a receiver is configured (`sls_detector_put rx_stop <commandline.html#term-rx_stop>`_).
  #. Increments the file index in the receiver, if a receiver is configured and file writing is enabled, so that the next acquisition does not overwrite the files (`sls_detector_put findex 3 <commandline.html#term-findex-n_value>`_).
  #. Resets the *acquiring* flag (`sls_detector_put clearbusy <commandline.html#term-clearbusy>`_ does this manually after an abort).

.. _stop acquire:

1.2.1 Stopping the Acquisition
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

To stop `sls_detector_acquire <commandline.html#term-acquire>`_:

- type 'q' and press Enter in the same terminal, or
- run `sls_detector_put stop <commandline.html#term-stop>`_ in another terminal.

Both methods will stop detector acquisition, after which the receiver, if configured, will finish on its own.

1.2.2 Aborted with Ctrl + C
~~~~~~~~~~~~~~~~~~~~~~~~~~~

If aborted using 'Ctrl + C' by mistake,

 .. code-block:: bash

  # stop detector acquisition
  sls_detector_put stop
  # stop receiver (if configured)
  sls_detector_put rx_stop
  # clear acquiring flag in client shared memory. 
  # Otherwise, it will fail at the next sls_detector_acquire command.
  sls_detector_put clearbusy


.. _blocked commands:

1.2.3 Blocked Commands During Acquisition
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

During `sls_detector_acquire <commandline.html#term-acquire>`_, commands to the detector's control server (which handles most commands) are blocked until the acquisition finishes. However, some commands, such as the following, go to the stop server, which exists so they can be executed even during an acquisition.

- `stop <commandline.html#term-stop>`_
- `status <commandline.html#term-status-running-error-transmitting-finished-waiting-idle>`_
- `temp_fpga <commandline.html#term-temp_fpga-n_value>`_
- `reg <commandline.html#term-reg-address-32-bit-value-optional-validate>`_
- `framesl <commandline.html#term-framesl>`_
- `triggersl <commandline.html#term-triggersl>`_
- `delayl <commandline.html#term-delayl>`_
- `periodl <commandline.html#term-periodl>`_


.. _acquire zmq:

1.2.4 Acquisition with sls_detector_acquire_zmq
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

sls_detector_acquire_zmq is the same as `sls_detector_acquire <commandline.html#term-acquire>`_, with these differences:

- The client also opens zmq sockets to `zmqip <commandline.html#term-zmqip-x.x.x.x>`_ and `zmqport <commandline.html#term-zmqport-port>`_. The data arriving on them is discarded.
- After stopping the receiver listener and incrementing the file index, it also waits until the end of acquisition has arrived on these zmq streams. This is only done if a receiver is configured.
- No progress is printed and typing 'q' does not stop the acquisition. Use `sls_detector_put stop <commandline.html#term-stop>`_ from another terminal instead.

It is mainly used for Moench, where a post processor sits between the receiver and the client: it picks up the zmq stream from the receiver, processes it (and can write the files instead of the receiver) and streams it on to the client. This way, the command only returns when the post processor is also done.

.. _acquire start stop:

1.3 Acquisition Cycle with Individual Commands (start/stop etc.)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

`start <commandline.html#term-start>`_ is a non-blocking command: it returns as soon as the detector has started. If starting fails, the error is shown, but the command does not tell when the acquisition is done. For that, poll `status <commandline.html#term-status-running-error-transmitting-finished-waiting-idle>`_ until it is *idle* (or *stopped*).

Unlike the `sls_detector_acquire <commandline.html#term-acquire>`_ command, these steps have to be done manually:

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





2. Acquisition Settings
-----------------------

These parameters define how many images are taken and when. They include the number of frames and triggers, exposure time, period, delay and timing mode. Set them before starting an acquisition.

2.1 Commands
^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 18 82

   * - Command
     - Description
   * - `timing <commandline.html#term-timing-auto-trigger-gating-burst_trigger-trigger_gating>`_ 
     - Timing mode. Decides what starts the acquisition, each frame or series of frames, and what defines the exposure.
     
       See :ref:`Timing Modes` and use `timinglist <commandline.html#term-timinglist>`_ to get the timing modes available for the connected detector.
   * - `triggers <commandline.html#term-triggers-n_triggers>`_
     - Number of triggers per acquisition. Basically, triggers a frame series.Only used in modes with external triggers (or software triggers). In *auto* timing mode, it is ignored. Cannot be set for a single module.
   * - `frames <commandline.html#term-frames-n_frames>`_
     - Number of frames per acquisition. In a mode with external triggers, it is the number of frames per trigger. Cannot be set for a single module.
   * - `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_
     - Exposure time of each frame. Ignored in gating modes, where the external gate signal defines the exposure.
   * - `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_
     - Time from the start of one frame to the start of the next, within one series of frames. It includes the exposure time and the dead time of the detector. The wait to reach this period is ignored if there is only one frame.
   * - `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_
     - Delay after the trigger before the first frame starts. Only used with external triggers. [Jungfrau][Moench][Mythen3][Gotthard2]
   * - `gates <commandline.html#term-gates-n_gates>`_
     - Number of external gates per acquisition. Only used in gating modes. [Mythen3]

All time commands accept an optional unit (ns, us, ms, s).

.. code-block:: bash

    sls_detector_put exptime 10 us
    sls_detector_put period 1ms
    sls_detector_get exptime ms

The total number of images in one acquisition is::

    #images = #frames x #triggers

.. note ::

  Some detectors are also affected by extra parameters such as `bursts <commandline.html#term-bursts-n_bursts>`_  for Gotthard2 and `extrastoragecells <commandline.html#term-extrastoragecells-0-15>`_ for Jungfrau (see :ref:`Detector Specific Acquisition Parameters`).

During an acquisition, `framesl <commandline.html#term-framesl>`_, `triggersl <commandline.html#term-triggersl>`_, `delayl <commandline.html#term-delayl>`_ and `periodl <commandline.html#term-periodl>`_ gives what is left of the number of frames, triggers, delay and period. [Jungfrau][Moench][Mythen3][Gotthard2]


2.2 Typical Examples
^^^^^^^^^^^^^^^^^^^^^^

**Example 1: One Frame per External Trigger (most common)**

.. figure:: images/Acquisition_settings_one_frame.svg
   :width: 100%

   Acquisition settings in *trigger* timing mode, with 3 triggers and 1 frame per trigger. The period is not used, since only one frame is taken per trigger.

.. code-block:: bash

  sls_detector_put timing trigger
  sls_detector_put delay 10ms
  sls_detector_put frames 1
  sls_detector_put triggers 3
  sls_detector_put exptime 2us
  sls_detector_acquire

After `sls_detector_acquire <commandline.html#term-acquire>`_, the detector waits for a trigger. 10 ms after each trigger, it takes a single frame with 2 us exposure and then waits for the next trigger. After the 3rd trigger (3 images), the acquisition ends and the detector returns to idle. The period is not needed here, as there is only one frame per trigger.


**Example 2: Series of Frames per External Trigger**

.. figure:: images/Acquisition_settings.svg
   :width: 100%

   Acquisition settings in *trigger* timing mode, with 2 triggers and 3 frames per trigger. In *auto* timing mode there are no triggers, no delay and no *waiting* status: the frames start right after the start command.

.. code-block:: bash

  sls_detector_put timing trigger
  sls_detector_put delay 10ms
  sls_detector_put frames 3
  sls_detector_put triggers 2
  sls_detector_put exptime 2us
  sls_detector_put period 2ms
  sls_detector_acquire

After `sls_detector_acquire <commandline.html#term-acquire>`_, the detector waits for a trigger. 10 ms after each trigger, it takes a series of 3 frames, each with 2 us exposure, one every 2 ms. After each series, it waits for the next trigger. After the 2nd series (6 images), the acquisition ends and the detector returns to idle.

The different timing modes, and which detectors support each one, are described in detail in :ref:`Timing Modes`.



2.3 Actual Period: Reality May Run Longer
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Every detector usually needs some time between the end of one exposure and the start of the next one (for readout, reset etc.). This is the dead time. So, the period must be at least::

    period >= exptime + dead time

The dead time depends on the detector, the firmware version and some settings (for example readout speed or dynamic range).

.. note ::

    The software does not check this limit. If the period is set shorter than possible, the exposure time has priority and the frames are taken at the fastest possible rate, which means the actual period is longer than the period that is set. The actual period can be checked from the timestamp in the image header or from the resulting frame rate.


.. _Timing Modes:

2.4 Timing Modes
^^^^^^^^^^^^^^^^

The timing mode is set with the `timing <commandline.html#term-timing-auto-trigger-gating-burst_trigger-trigger_gating>`_ command. Not every detector supports every mode.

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

The table below shows which parameters are used in each timing mode (x = used, blank = ignored):

.. list-table::
   :header-rows: 1
   :stub-columns: 1
   :widths: 16 14 18 18 16 18

   * - Parameter
     - auto
     - trigger
     - gating
     - burst_trigger
     - trigger_gating
   * - `frames <commandline.html#term-frames-n_frames>`_
     - x
     - x\ :sup:`1`
     - x\ :sup:`3`
     - x
     - x (per trigger)
   * - `triggers <commandline.html#term-triggers-n_triggers>`_
     -
     - x
     - x\ :sup:`3` (Eiger only)
     - x\ :sup:`2`
     - x
   * - `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_
     - x
     - x
     -
     - x
     -
   * - `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_
     - x\ :sup:`4`
     - x\ :sup:`4`
     - x (Mythen3 only)
     - x
     - x\ :sup:`4`
   * - `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_
     -
     - x\ :sup:`5`
     -
     -
     - x
   * - `gates <commandline.html#term-gates-n_gates>`_
     -
     -
     - x (Mythen3 only)
     -
     - x

| :sup:`1` Eiger: frames is fixed to 1 in trigger mode and cannot be set. Use triggers for the number of images.
| :sup:`2` Eiger: triggers is fixed to 1 in burst trigger mode and cannot be set. Use frames for the number of images to take for the single trigger.
| :sup:`3` Eiger: only the total number of images, frames x triggers, matters.
| :sup:`4` Only if frames > 1.
| :sup:`5` Not available for Eiger.


2.4.1 auto
~~~~~~~~~~

The detector runs on its internal clock. The acquisition starts with `sls_detector_acquire <commandline.html#term-acquire>`_ (or `start <commandline.html#term-start>`_) and takes the given number of frames, each with the given exposure time and given period if possible. During this time, it is in 'running' state. After acquisition, it returns to idle. There is no external trigger or gate signal involved.

* Parameters used: `frames <commandline.html#term-frames-n_frames>`_, `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_, `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_ (only if frames > 1)
* Parameters ignored: `triggers <commandline.html#term-triggers-n_triggers>`_, `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_, `gates <commandline.html#term-gates-n_gates>`_

.. code-block:: bash

    sls_detector_put timing auto
    sls_detector_put frames 1000
    sls_detector_put exptime 10us
    sls_detector_put period 1ms
    sls_detector_acquire

For systems with several modules, see :ref:`Master Slaves Synchronization`.


2.4.2 trigger
~~~~~~~~~~~~~

After the acquisition is started, the detector waits for an external trigger (status: *waiting*). The external trigger only starts a series of frames. The trigger does *not* define the exposure time or the period: these still come from `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ and `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_.

For every trigger:

#. The trigger waits for a delay.
#. When the delay is over, the first series of frames start, with given exposure time.
#. The next frame starts after the given period, decrementing the number of frames left. This continuesuntil all the given frames have been taken.
#. The detector goes back to waiting for the next trigger, and the number of triggers left goes down by one.

The acquisition ends after the required triggers, each with the given frameshave been taken and the detector returns to idle.

* Parameters used: `frames <commandline.html#term-frames-n_frames>`_ (per trigger), `triggers <commandline.html#term-triggers-n_triggers>`_, `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_, `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_ (only if frames > 1), `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_
* Parameters ignored: `gates <commandline.html#term-gates-n_gates>`_

.. tip ::

    This allows a burst of images for each trigger, but the most common use is simpler: one image per trigger or a series of images for a single trigger.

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


.. note ::

    * A trigger that comes while the detector is still busy with the previous series is ignored. So, the time between triggers must be longer than `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_ + `frames <commandline.html#term-frames-n_frames>`_ x `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_ (`exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ + dead time for one frame per trigger). If the trigger rate is even slightly too high, every second trigger is lost.
    * delay 0 does not mean that the exposure starts exactly at the trigger edge. There is a small fixed latency, since the trigger is synchronized to the internal clock of the detector. Moreover, for charge integrating systems, a few microseconds for the reset, precharge and CDS phases are required.
    * Instead of a hardware trigger, a software trigger can be sent with the `trigger <commandline.html#term-trigger>`_ command (see :ref:`Acquisition Commands`).
    * For systems with several modules, see :ref:`Master Slaves Synchronization`.


2.4.3 gating
~~~~~~~~~~~~

[Eiger][Mythen3] The exposure is defined by an external gate signal: the detector counts while the gate is active.

* Eiger: each gate signal starts and stops one image.

  * Parameters used: `frames <commandline.html#term-frames-n_frames>`_ x `triggers <commandline.html#term-triggers-n_triggers>`_ (total number of images, one per gate signal)
  * Parameters ignored: `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_, `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_

* Mythen3: the frames start on the internal clock, as in *auto* mode. Within each frame, the detector counts during the external gate signals.

  * Parameters used: `frames <commandline.html#term-frames-n_frames>`_, `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_, `gates <commandline.html#term-gates-n_gates>`_ (number of gate signals per frame)
  * Parameters ignored: `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_, `triggers <commandline.html#term-triggers-n_triggers>`_, `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_


2.4.4 burst_trigger
~~~~~~~~~~~~~~~~~~~

[Eiger] Almost similar to the *trigger* mode, except there is only one trigger. One external trigger starts the whole acquisition of a series of frames. The frames are then taken with the internal `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ and `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_.

* Parameters used: `frames <commandline.html#term-frames-n_frames>`_ x `triggers <commandline.html#term-triggers-n_triggers>`_ (total number of images, all started by the one trigger), `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_, `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_
* Parameters ignored: `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_, `gates <commandline.html#term-gates-n_gates>`_

2.4.5 trigger_gating
~~~~~~~~~~~~~~~~~~~~

[Mythen3] An external trigger starts each frame and an external gate signal defines the exposure. It combines *trigger* (frame start) and *gating* (exposure).

* Parameters used: `triggers <commandline.html#term-triggers-n_triggers>`_, `frames <commandline.html#term-frames-n_frames>`_ (per trigger), `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_ (only if frames > 1), `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_, `gates <commandline.html#term-gates-n_gates>`_ (number of gate signals per frame)
* Parameters ignored: `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_


.. _Master Slaves Synchronization:

2.5 Master, Slaves and Synchronization
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

In a detector with several modules, one module can be the master and the others its slaves. How the modules are synchronized depends on the timing mode and the detector:

* *trigger* mode: typically, the external trigger is connected to the master and all the slaves, so that they start together via hardware. For Mythen3, the slaves instead get their trigger from the trigger output signal of the master.
* *auto* mode: Jungfrau and Moench can also be synchronized in auto mode, with the `sync <commandline.html#term-sync-0-1>`_ command (see :ref:`Jungfrau and Moench synchronization<Jungfrau Moench Synchronization>`). For Mythen3, this happens automatically, without a sync command: only the master runs in auto mode, and the slaves are triggered by its trigger output signal.
* Eiger: the master and slaves are synchronized by the hardware via the flatband cabling, without a sync command. The master waits for all the slaves to finish before it returns.

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - `master <commandline.html#term-master-0-1>`_
     - Sets one module as master and all the others as slaves, or returns true if a module is the master. For Eiger, it applies to half modules. For Mythen3, the master is detected automatically and cannot be changed. 
   * - `sync <commandline.html#term-sync-0-1>`_
     - [Jungfrau][Moench] Enables or disables synchronization between the modules.

Both can only be changed when the detector is idle.

For some detectors, the order in which the master and the slaves receive a command matters and this is internally handled by the client:

* `start <commandline.html#term-start>`_ and software `trigger <commandline.html#term-trigger>`_: slaves first, then the master. The slaves are then already waiting when the master starts.
* `stop <commandline.html#term-stop>`_: master first, then the slaves.

Otherwise, the command is sent to all modules in parallel. This depends on the detector:

.. list-table::
   :header-rows: 1

   * - Detector
     - Set master
     - sync command
     - Client sends start/trigger/stop in master/slave order
   * - Jungfrau, Moench
     - yes
     - yes
     - only if sync is 1 (otherwise in parallel)
   * - Gotthard2
     - yes (25um modules: detected at startup; 50um modules: all start as master, so it must be set)
     - no
     - always
   * - Mythen3
     - no, get only (detected by the hardware)
     - no
     - always
   * - Eiger
     - yes, but normally not needed (set by the hardware)
     - no
     - no, in parallel (hardware synchronizes the modules)

A detector with a single module does not need any of this.


.. _Detector Specific Acquisition Parameters:

2.6 Detector Specific Acquisition Settings
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

2.6.1 Eiger
~~~~~~~~~~~

**Timing modes:** auto, trigger, gating, burst_trigger

The detector only uses the total number of images, `frames <commandline.html#term-frames-n_frames>`_ x `triggers <commandline.html#term-triggers-n_triggers>`_. The difference between frames and triggers does not matter to the detector itself.

* *trigger*: each trigger starts one image with `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ exposure time. Frames is fixed to 1 and cannot be set, so `triggers <commandline.html#term-triggers-n_triggers>`_ is the number of images.
* *burst_trigger*: one trigger starts all `frames <commandline.html#term-frames-n_frames>`_ x `triggers <commandline.html#term-triggers-n_triggers>`_ images, which are then taken with the internal `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ and `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_.
* *gating*: each image starts and stops with the external signal. `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ is ignored.
* `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_ is not available.
* A software `trigger <commandline.html#term-trigger>`_ fails with an error if the detector is not yet ready for the next trigger.

**Additional parameters:**

.. list-table::
   :header-rows: 1
   :widths: 28 72

   * - Command
     - Description
   * - `subexptime <commandline.html#term-subexptime-duration-optional-unit-ns-us-ms-s>`_
     - Exposure time of a sub frame in 32 bit mode (`dr <commandline.html#term-dr-value>`_ 32). Each frame is then made of several sub frames, which are summed up. `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ is still the total exposure time of the frame.
   * - `subdeadtime <commandline.html#term-subdeadtime-duration-optional-unit-ns-us-ms-s>`_
     - Dead time between sub frames in 32 bit mode. Sub frame period = `subexptime <commandline.html#term-subexptime-duration-optional-unit-ns-us-ms-s>`_ + `subdeadtime <commandline.html#term-subdeadtime-duration-optional-unit-ns-us-ms-s>`_.
   * - `measuredperiod <commandline.html#term-measuredperiod-optional-unit-ns-us-ms-s>`_
     - Measured period between the last two frames (needs at least 2 frames).
   * - `measuredsubperiod <commandline.html#term-measuredsubperiod-optional-unit-ns-us-ms-s>`_
     - Measured period between the last two sub frames.


2.6.2 Jungfrau and Moench
~~~~~~~~~~~~~~~~~~~~~~~~~

**Timing modes:** auto, trigger

* The trigger mode works exactly as described in :ref:`Timing Modes` (trigger): the trigger only starts a series of `frames <commandline.html#term-frames-n_frames>`_ frames after `delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_. It is not a gated mode.
* The dead time is the same in auto and trigger mode.
* In auto mode, there is no software limit on the period. If it is shorter than exptime + dead time, the exposure time has priority and the real period is longer.
* In trigger mode, if the trigger rate is higher than 1 / (`delay <commandline.html#term-delay-duration-optional-unit-ns-us-ms-s>`_ + `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ + dead time) for one frame per trigger, every second trigger is lost.

.. _Jungfrau Moench Synchronization:

.. rubric:: Synchronization

In auto mode, there is no external trigger to start the modules together. The `sync <commandline.html#term-sync-0-1>`_ command synchronizes them in this case:

* sync 0: each module starts when it receives the start command over the network, so the modules do not start at exactly the same time.
* sync 1: the slaves wait for the master, and all modules start together.

In trigger mode, the external trigger is typically connected to the master and all the slaves, which then start together via hardware. In this case, it does not matter if sync is 0 or 1.

Synchronization with sync 1 requires:

* one module set as `master <commandline.html#term-master-0-1>`_. Otherwise, the acquisition fails to start with the error *No master module found*.
* flatband cabling between the master and the slaves, with a termination board.

.. code-block:: bash

    # module 0 is the master, all the others become slaves
    sls_detector_put 0:master 1
    # then enable synchronization
    sls_detector_put sync 1

If the slaves cannot be stopped in sync mode, see :ref:`Cannot stop slaves<Jungfrau Troubleshooting Sync Slaves Cannot Stop>`.

**Additional parameters (Jungfrau only):**

**Extra storage cells:** `extrastoragecells <commandline.html#term-extrastoragecells-0-15>`_

Number of additional storage cells (0-15, default 0). Only for chip v1.0 and in the future chipv1.2. With n additional storage cells, every frame (or trigger) takes a burst of n + 1 images, one in each storage cell, which are read out afterwards. So::

    #images = #frames x #triggers x (#extrastoragecells + 1)

The dead time in this burst mode is different from normal mode. All n + 1 images are read out after the burst, so the period must be at least::

    period >= (exptime + internal readout time (842 us) + storagecell_delay) x (#extrastoragecells + 1)

**Storage cell start:** `storagecell_start <commandline.html#term-storagecell_start-0-max>`_

Storage cell that stores the first image of the series. Default is 15.

**Storage cell delay:** `storagecell_delay <commandline.html#term-storagecell_delay-duration-0-1638375-ns-optional-unit-ns-us-ms-s>`_

Additional delay between 2 consecutive exposures in burst mode (storage cells). Only for chip v1.0 and in the future chipv1.2.

Extra storage cells can be used in *trigger* or *auto* timing mode.

.. note ::

  Before using these features, the users are strongly advised to discuss the mode of operation and its limitations with the detector development team.


.. figure:: images/Jungfrau_storage_cells.svg
   :width: 100%

   Jungfrau with additional storage cells, in *trigger* timing mode with 2 frames, 1 trigger and 3 extra storage cells. Each frame is a burst of 4 exposures, one per storage cell, read out after the burst. The first image is stored in the cell set by **storagecell_start**. The figure shows the detector configuration with frames=2 for generality, a more common case would be frames = 1 (one image per trigger).


.. tip ::

  Since the delays have offsets and the setup of burst mode operation is complex, it is strongly recommended to always inspect the 'exposure out' signal, along with the 'trigger' signal, on an oscilloscope.

2.6.3 Mythen3
~~~~~~~~~~~~~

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

* In a multi-module system, only the master module can run in auto mode. The other modules are set to trigger mode and are triggered by the master (see :ref:`Master Slaves Synchronization`).
* In parallel readout mode (`parallel <commandline.html#term-parallel-0-1>`_ 1), if `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ is too short, the acquisition ends with status *error* and takes fewer frames than expected.

**Additional parameters:**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - `exptime1 <commandline.html#term-exptime1-n_value>`_, `exptime2 <commandline.html#term-exptime2-n_value>`_, `exptime3 <commandline.html#term-exptime3-n_value>`_
     - Exposure time of each gate, with internal gating (auto and trigger). `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ sets all 3 at once.
   * - `gatedelay <commandline.html#term-gatedelay-duration-optional-unit-ns-us-ms-s>`_, `gatedelay1 <commandline.html#term-gatedelay1-duration-optional-unit-ns-us-ms-s>`_, `gatedelay2 <commandline.html#term-gatedelay2-duration-optional-unit-ns-us-ms-s>`_, `gatedelay3 <commandline.html#term-gatedelay3-duration-optional-unit-ns-us-ms-s>`_
     - Delay of all or each gate, with internal gating (auto and trigger).
   * - `gates <commandline.html#term-gates-n_gates>`_
     - Number of external gate signals per frame, with external gating (gating and trigger_gating). `exptime <commandline.html#term-exptime-duration-optional-unit-ns-us-ms-s>`_ is then ignored.
   * - `extsig <commandline.html#term-extsig-n_signal-signal_type>`_
     - Configures the external signals (trigger edge, polarity inversion).


2.6.4 Gotthard2
~~~~~~~~~~~~~~~

**Timing modes:** auto, trigger

Gotthard2 also has a burst mode, set with the `burstmode <commandline.html#term-burstmode-burst_internal-or-0-burst_external-or-1-cw_internal-or-2-cw_external-or-3>`_ command: *burst_internal* (default), *burst_external*, *cw_internal* or *cw_external*. *cw* is continuous mode. The burst mode changes how `frames <commandline.html#term-frames-n_frames>`_, `triggers <commandline.html#term-triggers-n_triggers>`_ and `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_ are used (internal and external variants behave the same here):

.. list-table::
   :header-rows: 1

   * - Burst mode
     - Timing mode
     - Behaviour
     - #images
   * - burst
     - auto
     - `bursts <commandline.html#term-bursts-n_bursts>`_ bursts, one every `burstperiod <commandline.html#term-burstperiod-duration-optional-unit-ns-us-ms-s>`_. Each burst has `frames <commandline.html#term-frames-n_frames>`_ frames, one every `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_.
     - frames x bursts
   * - burst
     - trigger
     - Each trigger starts one burst of `frames <commandline.html#term-frames-n_frames>`_ frames.
     - frames x triggers
   * - continuous
     - auto
     - Same as auto mode above: `frames <commandline.html#term-frames-n_frames>`_ frames, one every `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_.
     - frames
   * - continuous
     - trigger
     - Each trigger takes one frame. `frames <commandline.html#term-frames-n_frames>`_ and `period <commandline.html#term-period-duration-optional-unit-ns-us-ms-s>`_ are ignored.
     - triggers

**Additional parameters:**

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Command
     - Description
   * - `burstmode <commandline.html#term-burstmode-burst_internal-or-0-burst_external-or-1-cw_internal-or-2-cw_external-or-3>`_
     - *burst_internal* (default), *burst_external*, *cw_internal* or *cw_external* (default for continuous mode) (see table above).
   * - `bursts <commandline.html#term-bursts-n_bursts>`_
     - Number of bursts per acquisition. Only in burst mode with auto timing. The maximum number of frames per burst is 2720.
   * - `burstperiod <commandline.html#term-burstperiod-duration-optional-unit-ns-us-ms-s>`_
     - Period between 2 bursts. Only in burst mode with auto timing.
   * - `burstsl <commandline.html#term-burstsl>`_
     - Number of bursts left during an acquisition. Only in burst mode with auto timing.
   * - `timingsource <commandline.html#term-timingsource-internal-external>`_
     - | *internal*: Crystal oscillator on the detector itself.

       *external*: Timing signal from the EuXFEL facility, connected via an RJ45 connector.
