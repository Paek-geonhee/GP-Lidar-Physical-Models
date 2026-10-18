#!/usr/bin/env python3
"""Run the stdlib validation/render tests for intensity_progress.py."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from intensity_progress import ProgressTests


if __name__ == "__main__":
    unittest.main(verbosity=2)
