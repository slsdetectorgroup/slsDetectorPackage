import pytest 
import shutil
import socket
import sys 
import time

from conftest import session_simulator

from slsdet import Detector
from slsdet.utils import element_if_equal

from slsdet._slsdet import slsDetectorDefs
from utils_for_test import (
    Log,
    LogLevel,
)

detectorType = slsDetectorDefs.detectorType

@pytest.mark.detectorintegration
@pytest.mark.parametrize(
    "session_simulator",
    [
        ("eiger", 1, 20)
    ],
    indirect=True,
)
def test_zmq_reconnect(session_simulator, request):
    """ Test changing zmq ports and zmq hwm with zmq sockets connected (reconnect). """
    det_type, num_interfaces, num_mods, d = session_simulator
    assert d is not None
    assert d.type == detectorType.EIGER


    d.rx_zmqstream = True
    assert d.rx_zmqstream == True

    port = 14000
    hwm = 2

    for _ in range(10):
        d.rx_zmqport = port
        d.rx_zmqhwm = hwm
        Log(LogLevel.INFOGREEN, f"Set zmqport={port}, zmqhwm={hwm}")

        port += 1000
        hwm += 5
        time.sleep(1)


    Log(LogLevel.INFOGREEN, f"✅ {request.node.name} passed")


def _host_ip():
    """ Non-loopback ip of this host (arping does not work on lo), None if not found. """
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        # no packets sent, only selects the route/interface
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
    except OSError:
        return None
    finally:
        s.close()
    return None if ip.startswith("127.") else ip


requires_arping = pytest.mark.skipif(
    shutil.which("arping") is None, reason="arping not installed"
)


@pytest.mark.detectorintegration
@requires_arping
@pytest.mark.parametrize(
    "session_simulator",
    [
        ("moench", 1, 2)
    ],
    indirect=True,
)
def test_arping_error_on_lo(session_simulator, request):
    """ Test arping on lo (not ARPable) gives the actual arping error. """
    det_type, num_interfaces, num_mods, d = session_simulator
    assert d is not None
    assert d.type == detectorType.MOENCH

    # simulator udp_dstip is localhost (lo)
    d.udp_dstip = 'auto'

    with pytest.raises(RuntimeError, match="not ARPable"):
        d.rx_arping = True
    assert d.rx_arping == False

    Log(LogLevel.INFOGREEN, f"✅ {request.node.name} passed")


@pytest.mark.detectorintegration
@requires_arping
@pytest.mark.parametrize(
    "session_simulator",
    [
        ("moench", 1, 2)
    ],
    indirect=True,
)
def test_zmq_rebind_with_arping(session_simulator, request):
    """ Test receiver zmq socket can be recreated (rebind) after arping
    process is started (arping child must not hold the zmq port). """
    det_type, num_interfaces, num_mods, d = session_simulator
    assert d is not None
    assert d.type == detectorType.MOENCH

    ip = _host_ip()
    if ip is None:
        pytest.skip("no ARPable (non-loopback) interface for arping")

    hwm = 2

    try:
        # arping does not work on lo, use an ARPable interface
        d.udp_dstip = ip

        # zmq socket bound before arping process is forked
        d.rx_zmqstream = True
        assert d.rx_zmqstream == True

        d.rx_arping = True
        assert d.rx_arping == True

        # recreates (rebinds) the receiver zmq socket, fails if the
        # arping child still holds the zmq port
        d.rx_zmqhwm = hwm
        assert element_if_equal(d.rx_zmqhwm) == hwm
        assert d.rx_zmqstream == True

    finally:
        d.rx_arping = False
        d.udp_dstip = 'auto'

    assert d.rx_arping == False

    Log(LogLevel.INFOGREEN, f"✅ {request.node.name} passed")
