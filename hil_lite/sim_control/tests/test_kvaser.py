import pytest


@pytest.mark.local
def test_kvaser_channels():
    from canlib import canlib

    channel_num = canlib.getNumberOfChannels()
    assert channel_num == 2
