Dependencies
=========================

While we value few dependencies some libraries are required in 
order to not have to reinvent the wheel. Due to the state of package
management in C++ we decided to bundle some of them with our source
code. These are found in the libs/ directory. 

-----------------------
Core
-----------------------
To use the basic building blocks, meaning sls_detector_get/put and
the libraries, these are needed:

 * Linux, preferably recent kernel (currently no cross platform support)
    * POSIX threads (``pthread``)
    * ``librt`` (only for glibc < 2.34)
 * CMake >= 3.15
 * C++17 compatible compiler. (We test with gcc and clang)

Additionally the core requires the following dependencies: 

 * ZeroMQ 4.3.5 (packaged in libs)
 * rapidjson 1.1.0 (packaged in libs)

.. note:: 

    Both ZeroMQ and rapidjson are bundled in libs. One does not need to pre-install them on the system. 

    Alternatively, refer to the :ref:`zeromq notes<zeromq installation>` to fetch zeromq from GitHub or use system zeromq installation.


------------------------------------
Dependencies to build Python module
------------------------------------

To build the python module the following dependencies are needed: 

 * Python >= 3.8
 * pybind11 2.13.6 (packaged in libs)
 * scikit-build-core >= 1.1
 * numpy
  
.. note:: 

    pybind11 is bundled in libs. One does not need to pre-install it on the system. 
    
    Alternatively, refer to the :ref:`pybind11 notes<pybind installation>` to fetch pybind11 from GitHub.

------------------------------------
Dependencies to build documentation
------------------------------------

To build this documentation that you are reading now the following dependencies are needed: 

 * Doxygen (to extract C++ classes etc.)
 * Breathe (Sphinx plugin to handle doxygen xml)
 * Sphinx with sphinx_rtd_theme

-------------------------
Dependencies to build GUI
-------------------------

To build the GUI the following dependencies are needed:

 * Qt 5.9
 * Qwt 6.1.5 (packaged in libs)

.. note:: 

    Qwt is bundled in libs. One does not need to pre-install it on the system.

------------------------------------------------------
Dependencies to build Moench and Jungfrau executables
------------------------------------------------------

To build the Moench and Jungfrau executables for preprocessing and calibration the following dependencies are needed:

 * libtiff

--------------------------------------------------
Dependencies to build with HDF5
--------------------------------------------------

To write HDF5 files from the receiver (``-DSLS_USE_HDF5=ON``) the following dependencies are needed:

 * HDF5 >= 1.10 (with C++ bindings)

--------------------------------------------------
Dependencies to build Tests
--------------------------------------------------

To build the tests the following dependencies are needed:

 * Catch2 2.13.8 (packaged in libs)

.. note:: 
    
    Catch2 is bundled in libs. One does not need to pre-install it on the system. 
