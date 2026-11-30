# to fix
- Makefile release target has no -O flag.
- detect_largest_motion_area_set_channel keeps a getMat() mapping alive while copying the same UMat (risk, untested).
- Alarm pixel writes have no bounds check.
- DoubleBuffer is not safe with concurrent writers (m_king_chain is written by two threads).

# features
- need to add web api endpoint feature

# repo cleanup
- SOC motion detector
    - cleanup code to folders
- add preview.gif
