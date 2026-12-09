// SPDX-License-Identifier: LGPL-3.0-or-other
// Copyright (C) 2021 Contributors to the SLS Detector Package
#pragma once

#include "MasterAttributes.h"

#include <filesystem>
#include <mutex>

namespace sls {

namespace masterFileUtility {

std::string CreateMasterBinaryFile(const std::filesystem::path &filePath,
                                   const std::string &fileNamePrefix,
                                   const uint64_t fileIndex,
                                   const bool overWriteEnable,
                                   const bool silentMode,
                                   MasterAttributes *attr);

#ifdef HDF5C
/** Sets close-on-exec on the file's fd (sec2 driver), so that it is not
 * inherited by exec'd child processes (e.g. arping). Logs a warning if it
 * fails. */
void SetCloseOnExec(const H5::H5File &fd);

void LinkHDF5FileInMaster(std::string &masterFileName,
                          std::string &dataFilename,
                          std::vector<std::string> parameterNames,
                          const bool silentMode, std::mutex *hdf5LibMutex,
                          size_t multiRoiSize);

std::string CreateMasterHDF5File(const std::filesystem::path &filePath,
                                 const std::string &fileNamePrefix,
                                 const uint64_t fileIndex,
                                 const bool overWriteEnable,
                                 const bool silentMode, MasterAttributes *attr,
                                 std::mutex *hdf5LibMutex);
defs::ROI GetGlobalPortRoi(const int iPort, const defs::xy portSize,
                           const int numPortsY);
int GetNumPortsInRoi(const defs::ROI roi, const defs::xy portSize);

std::string CreateVirtualHDF5File(
    const std::filesystem::path &filePath, const std::string &fileNamePrefix,
    const uint64_t fileIndex, const bool overWriteEnable, const bool silentMode,
    const int modulePos, const int numUnitsPerReadout,
    const uint32_t maxFramesPerFile, const int nPixelsX, const int nPixelsY,
    const uint32_t dynamicRange, const uint64_t numImagesCaught,
    const int numModX, const int numModY, const H5::DataType dataType,
    const std::vector<std::string> parameterNames,
    const std::vector<H5::DataType> parameterDataTypes,
    std::mutex *hdf5LibMutex, bool gotthard25um,
    std::vector<defs::ROI> multiRoi);
#endif
} // namespace masterFileUtility

} // namespace sls
