"""side_by_side.py: works out things that have nothing to do with each other on several processors. No part itself."""
import multiprocessing
import os

MOST = 8
at_work = None                          # what a process that was split off works on: it has it from the one before it


def one(number):
    return at_work(number)


def side_by_side(work, count):
    """[work(0), work(1), ...], in this order. What `work` gives has to be a thing that pickle can take along. Where the
    system can not split a process they are done one after the other, with the same result."""
    global at_work
    processes = min(MOST, count, (os.cpu_count() or 1) // 2)
    if processes < 2 or 'fork' not in multiprocessing.get_all_start_methods():
        return [work(number) for number in range(count)]
    at_work = work
    with multiprocessing.get_context('fork').Pool(processes) as pool:
        done = pool.map(one, range(count), 1)
    at_work = None
    return done
