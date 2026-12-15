use miniz_oxide::inflate::{
    core::{decompress, inflate_flags::*, DecompressorOxide},
    TINFLStatus,
};

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Row {
    x: f32,
    y: f32,
    z: f32,
    c: f32,
    s: f32,
    width: f32,
    depth: f32,
    spaces: i32,
    angle: f32,
}

fn unpack(mut src: &[u8]) -> Option<Vec<u8>> {
    let mut data = Vec::with_capacity(1916216);
    let mut block = vec![0; 65536];
    for i in 0..30 {
        let mut state = Box::new(DecompressorOxide::new());
        let (status, used, n) = decompress(
            &mut state,
            src,
            &mut block,
            0,
            TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF,
        );
        if status != TINFLStatus::Done || n != if i == 29 { 15672 } else { 65536 } {
            return None;
        }
        data.extend_from_slice(&block[..n]);
        if i < 29 {
            src = src.get((used + 15) & !15..)?;
        }
    }
    let hash = data.iter().fold(14695981039346656037u64, |h, &b| {
        (h ^ b as u64).wrapping_mul(1099511628211)
    });
    if hash != 0xafa8b256537665b7 {
        return None;
    }
    Some(data)
}

// Preserve manager order so diagnostics and inferred ends keep the same row IDs.
fn parse(d: &[u8]) -> Option<Vec<Row>> {
    let word = |i: usize| Some(u32::from_le_bytes(d.get(i..i + 4)?.try_into().ok()?));
    let float = |i| Some(f32::from_bits(word(i)?));
    let mut blocks = Vec::new();
    let mut p = 8;
    while d.get(p + 8..p + 16)? == [0xaa; 8] {
        blocks.push((word(p)?, word(p + 4)? as usize, 0));
        p += 16;
    }
    for (_, size, start) in &mut blocks {
        p = (p + 15) & !15;
        *start = p;
        p += *size;
        if p > d.len() {
            return None;
        }
    }
    let resolve = |i: usize| {
        let v = u64::from_le_bytes(d.get(i..i + 8)?.try_into().ok()?);
        let &(tag, size, pos) = blocks.get(((v & 4095) as usize).checked_sub(1)?)?;
        let offset = (v >> 20) as usize;
        (offset < size).then_some((tag, pos + offset))
    };
    let array = |i: usize| {
        let n = (word(i + 8)? & 65535) as usize;
        if n == 0 {
            return Some(Vec::new());
        }
        let (tag, start) = resolve(i)?;
        if tag != 7 {
            return None;
        }
        (0..n)
            .map(|k| resolve(start + k * 8))
            .collect::<Option<Vec<_>>>()
    };
    let root = blocks.iter().find(|b| b.0 == 0x447b8fe0)?.2;
    let mut rows = Vec::with_capacity(9434);
    for (_, lot) in array(root + 0x50)? {
        for (tag, z) in array(lot)? {
            if tag != 0xc1e82af8 {
                continue;
            }
            let (s, c) = (float(z + 0x74)? as f64).sin_cos();
            rows.push(Row {
                x: float(z + 96)?,
                y: float(z + 100)?,
                z: float(z + 104)?,
                c: c as f32,
                s: s as f32,
                width: float(z + 80)?.abs(),
                depth: float(z + 84)?.abs(),
                spaces: *d.get(z + 92)? as i32,
                angle: float(z + 40)?.abs(),
            });
        }
    }
    (rows.len() == 9434 && rows.iter().map(|r| r.spaces).sum::<i32>() == 39508).then_some(rows)
}

// Caller supplies a 445010 byte archive slice and storage for 9434 rows.
#[no_mangle]
pub unsafe extern "C" fn cr_rows(input: *const u8, output: *mut Row) -> i32 {
    let Some(rows) = unpack(std::slice::from_raw_parts(input, 445010)).and_then(|d| parse(&d))
    else {
        return 0;
    };
    std::ptr::copy_nonoverlapping(rows.as_ptr(), output, rows.len());
    rows.len() as i32
}
