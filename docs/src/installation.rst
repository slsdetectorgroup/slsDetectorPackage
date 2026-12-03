

.. _Installation:


Installation
===============

.. contents::
   :local:
   :depth: 2
   :backlinks: top


Overview
--------------

The ``slsDetectorPackage`` provides core detector software implemented in C++, along with Python bindings packaged as the ``slsdet`` Python extension module. Choose the option that best fits your environment and use case.

:ref:`conda pre-built binaries`: 
Install pre-built binaries for the C++ client, receiver, GUI and the Python API (``slsdet``), simplifying setup across platforms.

:ref:`pip`:
Install only the Python extension module, either by downloading the pre-built library from PyPI or by building the extension locally from source.

:ref:`build from source`: 
Compile the entire package yourself, including both the C++ core and the Python bindings, for maximum control and customization. However, make sure that you have the :doc:`dependencies <../dependencies>` installed. If installing using conda, conda will manage the dependencies. Avoid installing packages with pip and conda simultaneously.



   
.. _conda pre-built binaries:

1. Install pre-built binaries using conda (Recommended)
--------------------------------------------------------

Conda is not only useful to manage python environments but can also
be used as a user space package manager. Please use released tags for stability.

We have four different packages available:
    ==============     =============================================
    Package             Description
    ==============     =============================================
    slsdetlib           shared libraries and command line utilities 
    slsdetgui           GUI
    slsdet              Python bindings
    moenchzmq           moench
    ==============     =============================================

.. code-block:: bash

    #Add channels for dependencies and our library
    conda config --add channels conda-forge
    conda config --add channels slsdetectorgroup
    conda config --set channel_priority strict

    #create and activate an environment with our library
    #replace 10.1.0 with the required tag
    conda create -n myenv slsdetlib=10.1.0
    conda activate myenv

    #ready to use
    sls_detector_get exptime
    ...


.. code-block:: bash

    #List available versions
    # lib and binaries
    conda search slsdetlib
    # python
    conda search slsdet
    # gui
    conda search slsdetgui
    # moench
    conda search moenchzmq


.. _pip:

2. Pip
-------
The Python extension module ``slsdet`` can be installed using pip.

.. code-block:: bash
    
    #Install the Python extension module from PyPI
    pip install slsdet

    # or install the python extension locally from source
    git clone https://github.com/slsdetectorgroup/slsDetectorPackage.git --branch 10.1.0
    cd slsDetectorPackage
    pip install .


.. _build from source:

3. Build from source
-------------------------

3.1. Download Source Code 
^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: bash

    git clone https://github.com/slsdetectorgroup/slsDetectorPackage.git --branch 10.1.0

.. _build from source using cmake:



3.2. Build from Source
^^^^^^^^^^^^^^^^^^^^^^^^^^

One can either build using cmake (recommended) or use the in-built cmk.sh script.

3.2.1. Build using CMake
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^


.. code-block:: bash

    # outside slsDetectorPackage folder
    mkdir build && cd build

    # configure & generate Makefiles using cmake by listing all your options 
    # (alternately use ccmake described below)
    # cmake3 instead of cmake for some systems
    
    # eg. enable gui option (without conda)
    cmake ../slsDetectorPackage -DSLS_USE_GUI=ON
    # eg. enable python from virtual env, hdf5 and simulator options
    cmake ../slsDetectorPackage -DSLS_USE_PYTHON=ON -DPython_FIND_VIRTUALENV=ONLY -DSLS_USE_HDF5=ON -DSLS_USE_SIMULATOR=ON

    # compiled to the build/bin directory
    make -j12 #or whatever number of cores you are using to build


To install in a clean custom directory and to use the slsDetectorPackage 
libraries and headers in your project, specify the install directory 
(eg. /your/install/path). 

.. code-block:: bash

    # outside slsDetectorPackage folder
    mkdir build && cd build
    # configure & generate Makefiles
    cmake ../slsDetectorPackage -DCMAKE_INSTALL_PREFIX=/your/install/path
    # compile
    make -j12
    # install headers and libs in /your/install/path directory
    make install

.. note ::   

    Please refer to `api examples <https://github.com/slsdetectorgroup/api-examples>`__ 
    on how to compile your project using the installed headers and libs.
    

Instead of the cmake command, one can use ccmake to get a list of options to configure and generate Makefiles at ease.

.. code-block:: bash

    # ccmake3 for some systems
    ccmake ..
 
    # choose the options
    # first press [c] - configure (until you see [g])
    # then press [g] - generate


===============================     ===============================
Example cmake options               Comment
===============================     ===============================
-DSLS_USE_PYTHON=ON                 Python
-DPython_FIND_VIRTUALENV=ONLY       Python from the conda env 
-DSLS_USE_GUI=ON                    GUI
-DSLS_USE_HDF5=ON                   HDF5
-DSLS_USE_SIMULATOR=ON              Simulator
-DSLS_BUILD_SHARED_LIBRARIES=ON     Builds shared libraries
===============================     ===============================


3.2.2. Build using in-built cmk.sh script
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^


.. code-block:: bash

    The binaries are generated in slsDetectorPackage/build/bin directory.

    Usage: $0 [-b] [-c] [-d <HDF5 directory>] [-e] [-g] [-h] [-i] 
    [-j <Number of threads>] [-k <CMake command>] [-l <Install directory>] 
    [-m] [-n] [-p] [-r] [-s] [-t] [-u] [-z]  
    -[no option]: only make
    -b: Builds/Rebuilds CMake files normal mode
    -c: Clean
    -d: HDF5 Custom Directory
    -e: Debug mode
    -g: Build/Rebuilds gui
    -h: Builds/Rebuilds Cmake files with HDF5 package
    -i: Builds tests
    -j: Number of threads to compile through
    -k: CMake command
    -l: Install directory
    -m: Manuals
    -n: Manuals without compiling doxygen (only rst)
    -p: Builds/Rebuilds Python API
    -r: Build/Rebuilds only receiver
    -s: Simulator
    -t: Build/Rebuilds only text client
    -u: Chip Test Gui
    -z: Moench zmq processor

    
    # display all options
    ./cmk.sh -?

    # new build and compile in parallel (recommended basic option):
    ./cmk.sh -cbj5

    # new build, python and compile in parallel:
    ./cmk.sh -cbpj5

    #For rebuilding only certain sections
    ./cmk.sh -tg #only text client and gui
    ./cmk.sh -r #only receiver


3.2.3. Build RPM packages
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

CPack builds separate RPMs for the command line tools (``cli``), receiver
executables (``receiver``), Moench processing tools (``zmq``), and GUI (``gui``).
Install ``rpm-build`` and the dependencies for the selected features, and build
on the target distribution or a matching container.

For example, to package the command line tools, receiver and GUI:

.. code-block:: bash

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr -DSLS_USE_GUI=ON \
        -DSLS_INSTALL_VERSIONED_BINARIES=ON
    cmake --build build -j4
    cpack --config build/CPackConfig.cmake -G RPM \
        -D 'CPACK_COMPONENTS_ALL=cli;receiver;gui' -B build

Select only components enabled in the build. Add ``-DSLS_USE_MOENCH=ON`` and
the ``zmq`` component to package the Moench tools.

``SLS_INSTALL_VERSIONED_BINARIES=ON`` includes the project version in the RPM
package names, for example ``slsdetectorpackage-10.1.0-cli`` and
``slsdetectorpackage-10.1.0-gui``. Installed executables also receive a version
suffix, such as ``sls_detector_get-10.1.0`` and ``slsDetectorGui-10.1.0``. This
allows RPMs for different project versions to be installed side by side.
RPM revisions of the same project version retain the same package names and
can be upgraded normally.

RPM filenames include the version once, for example
``slsdetectorpackage-cli-10.1.0-1.fc44.x86_64.rpm``. The package's internal name
remains ``slsdetectorpackage-10.1.0-cli`` and its RPM version remains ``10.1.0``.

The option also applies to Jungfrau processing tools and virtual detector
servers installed with ``cmake --install``. These are outside the current RPM
component selection. Executables in the build directory keep their original
names. With the option set to ``OFF`` (the default), installed executables and
RPM package names omit the project version.

The RPM components contain executables; Python bindings, libraries and headers
are not included. A full ``cmake --install`` still installs libraries and
headers at their usual paths, so use separate prefixes for full installations
of different versions.


3.3. Build on old distributions using conda
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

If your linux distribution doesn't come with a C++17 compiler (gcc>8) then 
it's possible to install a newer gcc using conda and build the slsDetectorPackage
using this compiler

.. code-block:: bash

    #Create an environment with the dependencies
    conda create -n myenv gxx_linux-64 cmake
    conda activate myenv

    # outside slsDetectorPackage folder
    mkdir build && cd build
    cmake ../slsDetectorPackage -DCMAKE_PREFIX_PATH=$CONDA_PREFIX
    make -j12


3.4. Build slsDetectorGui (Qt5)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

1. Using pre-built binary on conda

    .. code-block:: bash

        conda create -n myenv slsdetgui=10.1.0
        conda activate myenv


2. Using system installation on RHEL7/RHEL8

    .. code-block:: bash

        yum install qt5-qtbase-devel.x86_64
        yum install qt5-qtsvg-devel.x86_64

3. Using conda

    .. code-block:: bash

        #Add channels for dependencies and our library
        conda config --add channels conda-forge
        conda config --add channels slsdetectorgroup
        conda config --set channel_priority strict

        # create environment to compile
        # on rhel7
        conda create -n slsgui gxx_linux-64 gxx_linux-64 mesa-libgl-devel-cos6-x86_64 qt
        # on fedora or newer systems
        conda create -n slsgui qt

        # when using conda compilers, would also need libgl, but no need for it on fedora unless maybe using it with ROOT

        # activate environment
        conda activate slsgui

        # compile with cmake outside slsDetectorPackage folder
        mkdir build && cd build
        cmake ../slsDetectorPackage -DSLS_USE_GUI=ON
        make -j12

        # or compile with cmk.sh
        cd slsDetectorPackage
        ./cmk.sh -cbgj9


3.5. Build this documentation
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The documentation for the slsDetectorPackage is build using a combination 
of Doxygen, Sphinx and Breathe. The easiest way to install the dependencies
is to use conda 

.. code-block:: bash

    conda create -n myenv python=3.12 sphinx sphinx_rtd_theme breathe doxygen numpy


.. code-block:: bash

    # using cmake or ccmake to enable DSLS_BUILD_DOCS
    # outside slsDetectorPackage folder
    mkdir build && cd build
    cmake ../slsDetectorPackage -DSLS_BUILD_DOCS=ON

    make docs # generate API docs and build Sphinx RST
    make rst # rst only, saves time in case the API did not change


4. Pybind, Zeromq and fmt
--------------------------

.. _pybind installation:

| **Pybind11 for Python**
| pybind11 (v2.13.6) is built
|  * by default from tar file in repo (libs/pybind11/v2.13.6.tar.gz) 
|  * or use advanced option ``SLS_FETCH_PYBIND11_FROM_GITHUB`` [`Github: pybind11 <https://github.com/pybind/pybind11>`__].

.. _zeromq installation:

| **Zeromq**
| zeromq (v4.3.5) is built 
|  * by default from tar file in repo (libs/libzmq/libzmq-4.3.5.tar.gz) 
|  * or use advanced option ``SLS_FETCH_ZMQ_FROM_GITHUB`` [`Github: zeromq <https://github.com/zeromq/libzmq.git>`__].
|  * or use the system zeromq installation by passing the option ``-DSLS_USE_SYSTEM_ZMQ=ON`` to cmake.
|
.. _fmt installation:

| **Fmt**
| fmt (v12.1.0) is built
|  * by default from tar file in repo (libs/fmt/fmt-12.1.0.tar.gz)
|  * or use advanced option ``SLS_FETCH_FMT_FROM_GITHUB`` [`Github: fmt <https://github.com/fmtlib/fmt>`__].
