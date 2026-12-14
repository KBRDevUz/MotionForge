//! Bounded, allocation-free MessagePack structure validation. Not a scene decoder.
use std::io;

const MAX_DEPTH: usize = 96;
const MAX_NODES: u64 = 8_000_000;
const MODERN: [u8; 4] = [0x14, 0xd3, 0x82, 0x18];
const LEGACY: [u8; 4] = [0x25, 0x20, 0x00, 0x00];

#[derive(Debug, Clone, serde::Serialize, PartialEq, Eq)]
pub struct BinaryLayout {
    pub header_hex: String,
    pub family: &'static str,
    pub top_level_values: u64,
    pub first_array_len: Option<u64>,
    pub nodes: u64,
}

fn invalid(s: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, s)
}

struct Scanner<'a> {
    data: &'a [u8],
    pos: usize,
    nodes: u64,
}
impl Scanner<'_> {
    fn take(&mut self, n: usize) -> io::Result<&[u8]> {
        let end = self.pos.checked_add(n).ok_or_else(|| invalid("offset overflow"))?;
        let slice = self.data.get(self.pos..end).ok_or_else(|| invalid("truncated MessagePack"))?;
        self.pos = end;
        Ok(slice)
    }
    fn byte(&mut self) -> io::Result<u8> {
        Ok(self.take(1)?[0])
    }
    fn length(&mut self, n: usize) -> io::Result<u64> {
        let mut value = 0u64;
        for &b in self.take(n)? {
            value = (value << 8) | u64::from(b);
        }
        Ok(value)
    }
    fn skip(&mut self, n: u64) -> io::Result<()> {
        let n = usize::try_from(n).map_err(|_| invalid("length overflow"))?;
        self.take(n)?;
        Ok(())
    }
    fn children(&mut self, n: u64, depth: usize) -> io::Result<()> {
        if n > MAX_NODES.saturating_sub(self.nodes)
            || n > self.data.len().saturating_sub(self.pos) as u64 {
            return Err(invalid("container length exceeds remaining payload or node budget"));
        }
        for _ in 0..n {
            self.value(depth + 1)?;
        }
        Ok(())
    }
    // Return the array length only for an array at this position.
    fn value(&mut self, depth: usize) -> io::Result<Option<u64>> {
        if depth > MAX_DEPTH || self.nodes >= MAX_NODES {
            return Err(invalid("MessagePack depth or node budget exceeded"));
        }
        self.nodes += 1;
        let marker = self.byte()?;
        match marker {
            0x00..=0x7f | 0xe0..=0xff | 0xc0 | 0xc2 | 0xc3 => {}
            0x80..=0x8f => self.children(u64::from(marker & 15) * 2, depth)?,
            0x90..=0x9f => {
                let n = u64::from(marker & 15);
                self.children(n, depth)?;
                return Ok(Some(n));
            }
            0xa0..=0xbf => self.skip(u64::from(marker & 31))?,
            0xc1 => return Err(invalid("reserved MessagePack marker 0xc1")),
            0xc4 | 0xd9 => { let n = self.length(1)?; self.skip(n)?; }
            0xc5 | 0xda => { let n = self.length(2)?; self.skip(n)?; }
            0xc6 | 0xdb => { let n = self.length(4)?; self.skip(n)?; }
            0xc7..=0xc9 => {
                let n = self.length(1usize << (marker - 0xc7))?;
                self.skip(n + 1)?;
            }
            0xcc | 0xd0 => self.skip(1)?,
            0xcd | 0xd1 => self.skip(2)?,
            0xca | 0xce | 0xd2 => self.skip(4)?,
            0xcb | 0xcf | 0xd3 => self.skip(8)?,
            0xd4..=0xd8 => self.skip((1u64 << (marker - 0xd4)) + 1)?,
            0xdc | 0xdd => {
                let n = self.length(if marker == 0xdc { 2 } else { 4 })?;
                self.children(n, depth)?;
                return Ok(Some(n));
            }
            0xde | 0xdf => {
                let n = self.length(if marker == 0xde { 2 } else { 4 })?;
                self.children(n * 2, depth)?;
            }
        }
        Ok(None)
    }
}

pub fn inspect(data: &[u8]) -> io::Result<BinaryLayout> {
    let header = data.get(..4).ok_or_else(|| invalid("missing Prisma header"))?;
    let family = if header == MODERN.as_slice() {
        "observed-modern"
    } else if header == LEGACY.as_slice() {
        "observed-legacy"
    } else {
        return Err(invalid("unrecognized Prisma binary header; preserve original"));
    };
    let mut scan = Scanner { data: &data[4..], pos: 0, nodes: 0 };
    let mut values = 0;
    let mut first_array_len = None;
    while scan.pos < scan.data.len() {
        let root = scan.value(0)?;
        if values == 0 { first_array_len = root; }
        values += 1;
    }
    if values == 0 || first_array_len.is_none() {
        return Err(invalid("missing Prisma root array"));
    }
    if family == "observed-modern" && values != 1 {
        return Err(invalid("modern sample family must contain one root value"));
    }
    Ok(BinaryLayout {
        header_hex: header.iter().map(|b| format!("{b:02x}")).collect::<Vec<_>>().join(""),
        family,
        top_level_values: values,
        first_array_len,
        nodes: scan.nodes,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn accepts_modern_and_legacy_streams() {
        let mut data = MODERN.to_vec();
        data.extend([0x92, 0xc0, 0xa1, b'x']);
        let v = inspect(&data).unwrap();
        assert_eq!(v.first_array_len, Some(2));
        assert_eq!(v.top_level_values, 1);
        let mut legacy = LEGACY.to_vec();
        legacy.extend([0x91, 0x01, 0x02, 0x03]);
        assert_eq!(inspect(&legacy).unwrap().top_level_values, 3);
    }
    #[test]
    fn rejects_truncation_invalid_marker_and_bomb() {
        for payload in [&[0x91, 0xc1][..], &[0x91, 0xd9, 0x02, b'x'], &[0xdd, 0xff, 0xff, 0xff, 0xff]] {
            let mut bytes = MODERN.to_vec();
            bytes.extend_from_slice(payload);
            assert!(inspect(&bytes).is_err());
        }
        let mut bytes = MODERN.to_vec();
        bytes.extend(std::iter::repeat(0x91).take(100));
        bytes.push(0xc0);
        assert!(inspect(&bytes).is_err());
    }
}
