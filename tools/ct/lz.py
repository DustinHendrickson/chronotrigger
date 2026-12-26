"""lz.py: the game's compression, as UnpackData (C3:0557) reads it.

A stream starts with a word: how far on (from the byte after the word) its
first part ends. A part is groups of a flag byte and eight items, low bit
first: 0 a byte as it is, 1 a copy, two bytes: how far back, and over that the
length less 3. The byte where a part ends says how the word is split (top two
bits clear: 12 bits back and 4 of length, else 11 and 5) and how many items the
one group after it has, 0 when there is none; the word after it says where that
group ends."""


def unpack(d, o=0):
    return unpack_size(d, o)[0]


def unpack_size(d, o=0):
    """(the unpacked bytes, how many packed ones)."""
    end = o + 2 + (d[o] | d[o + 1] << 8)
    wide = bool(d[end] & 0xC0)
    back = 0x7FF if wide else 0xFFF
    shift = 3 if wide else 4
    i, out, left = o + 2, bytearray(), 8
    while True:
        while i != end:
            f = d[i]
            i += 1
            n, left = left, 8
            for b in range(n):
                if f >> b & 1:
                    v = d[i] | d[i + 1] << 8
                    i += 2
                    p = len(out) - (v & back)
                    for k in range((v >> 8 >> shift) + 3):
                        out.append(out[p + k])
                else:
                    out.append(d[i])
                    i += 1
        n = d[end] & 0x3F
        if not n:
            return bytes(out), end + 1 - o
        left = n
        i = end + 3
        end = o + (d[end + 1] | d[end + 2] << 8)


def matches(s, N=4096, F=18):
    """What the game's own packer chose at each step, so that packed code is
    bit exact: [(place, how many bytes, how far back)], 1 and 0 for a byte as
    it is. The matches are those of a binary search tree over the last bytes
    (the classic LZSS encoder), which decide between places of equal length."""
    n, text = len(s), s + bytes(F)
    left, right, dad, root = {}, {}, {}, {}

    def hang(p, q):
        """q (or nothing) takes p's place under p's parent."""
        d = dad[p]
        if q is not None:
            dad[q] = d
        if d is None:
            if q is None:
                del root[text[p]]
            else:
                root[text[p]] = q
        elif right[d] == p:
            right[d] = q
        else:
            left[d] = q

    def insert(r):
        left[r] = right[r] = None
        pos = most = 0
        p = root.get(text[r])
        if p is None:
            root[text[r]], dad[r] = r, None
            return pos, most
        while True:
            i = 0
            while i < F and text[r + i] == text[p + i]:
                i += 1
            if i > most:
                pos, most = p, i
                if i == F:
                    break
            side = right if text[r + i] >= text[p + i] else left
            if side[p] is None:
                side[p], dad[r] = r, p
                return pos, most
            p = side[p]
        hang(p, r)
        for side in (left, right):
            side[r] = side[p]
            if side[p] is not None:
                dad[side[p]] = r
        del dad[p]
        return pos, most

    def delete(p):
        if p not in dad:
            return
        q = left[p] if right[p] is None else right[p] if left[p] is None else None
        if left[p] is not None and right[p] is not None:
            q = left[p]
            if right[q] is not None:
                while right[q] is not None:
                    q = right[q]
                right[dad[q]] = left[q]
                if left[q] is not None:
                    dad[left[q]] = dad[q]
                left[q] = left[p]
                dad[left[p]] = q
            right[q] = right[p]
            dad[right[p]] = q
        hang(p, q)
        del dad[p]
    out, at = [], 0
    pos, most = insert(0)
    while at < n:
        k = min(most, n - at)
        k = k if k > 2 else 1
        out.append((at, k, at - pos if k > 1 else 0))
        for _ in range(k):
            at += 1
            delete(at - (N - F))
            if at < n:
                pos, most = insert(at)
    return out


def pack(s):
    """The stream unpack() reads, as the game's packer wrote it (12 bits back)."""
    groups, items = [], matches(s)
    for i in range(0, len(items), 8):
        flag, b = 0xFF << len(items[i:i + 8]) & 0xFF, b''      # bits past the last item are set
        for j, (at, k, back) in enumerate(items[i:i + 8]):
            if k > 1:
                flag |= 1 << j
                v = back | (k - 3) << 12
                b += bytes((v & 255, v >> 8))
            else:
                b += s[at:at + 1]
        groups.append(bytes((flag,)) + b)
    over = len(items) % 8
    word = lambda v: bytes((v & 255, v >> 8))
    first = b''.join(groups[:-1] if over else groups)
    out = word(len(first)) + first
    if over:
        out += bytes((over,)) + word(len(out) + 3 + len(groups[-1])) + groups[-1]
    return out + b'\0'
