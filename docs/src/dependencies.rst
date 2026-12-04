Dependencies
=============

While we value few dependencies some libraries are required in 
order to not have to reinvent the wheel. Due to the state of package
management in C++ we decided to bundle some of them with our source
code. These are found in the libs/ directory.

.. note:: 
    No pre-installation is required for the libraries bundled in the libs/ directory.

-----
Core
-----
For the libraries and the client executables:

 * Linux, preferably recent kernel (currently no cross platform support)
    * POSIX threads (pthread)
    * librt (only for glibc < 2.34)
 * CMake >= 3.15
 * C++17 compatible compiler (tested with gcc and clang)

Additionally the core requires the following dependencies: 

 * fmt 12.1.0 (packaged in libs)
 * ZeroMQ 4.3.5 (packaged in libs)
 * rapidjson 1.1.0 (packaged in libs)

.. note:: 

    To fetch ZeroMQ from GitHub or use a system installation, refer to the :ref:`zeromq notes<zeromq installation>`.

    To fetch fmt from GitHub, refer to the :ref:`fmt notes<fmt installation>`.

    

--------------
Python module
--------------

 * Python >= 3.8
 * pybind11 2.13.6 (packaged in libs)
 * scikit-build-core >= 1.1
 * numpy
  
.. note:: 
   
    To fetch pybind11 from GitHub, refer to the :ref:`pybind11 notes<pybind installation>`.

--------------
Documentation
--------------

For this documentation:

 * Doxygen (to extract C++ classes etc.)
 * Breathe (Sphinx plugin to handle doxygen xml)
 * Sphinx with sphinx_rtd_theme

----
GUI
----

 * Qt 5.9
 * Qwt 6.1.5 (packaged in libs)

--------------------------------
Moench and Jungfrau executables
--------------------------------

For preprocessing and calibration:

 * libtiff

-----------------------------
HDF5 file format in Receiver
-----------------------------

 * HDF5 >= 1.10 (with C++ bindings)

------
Tests
------

 * Catch2 2.13.8 (packaged in libs)
