"""scene_whirl.py: how the figures of the whirl move: which of a character's own animations it has there, and which
way it looks in each quarter of the circle."""
from convert.scene_program import Program

MOTIONS, LOOKS = 0x7642, 0x771D
CHARACTERS, QUARTERS = 7, 4


def build(rom, pack):
    program = Program(rom)
    pack.numbers('whirl_motions', 'u8', program.u8(MOTIONS, CHARACTERS))
    pack.numbers('whirl_looks', 'u8', program.u8(LOOKS, QUARTERS))
