use rusty_opus::OpusDecoder;

// Input and output are disjoint buffers owned by the plugin for this call.
#[no_mangle]
pub unsafe extern "C" fn cr_decode(
    src: *const u8,
    len: usize,
    dst: *mut i16,
    frames: usize,
) -> i32 {
    let data = std::slice::from_raw_parts(src, len);
    let output = std::slice::from_raw_parts_mut(dst, frames);
    let Ok(mut dec) = OpusDecoder::new(48000, 1) else {
        return 0;
    };
    let mut buf = [0f32; 5760];
    let mut skip = 312usize;
    let mut written = 0;
    for mut block in data.chunks(2048) {
        while block.len() >= 2 {
            let size = u16::from_le_bytes([block[0], block[1]]) as usize;
            if size == 0 {
                break;
            }
            let Some(packet) = block.get(2..2 + size) else {
                return 0;
            };
            let Ok(n) = dec.decode(packet, 5760, &mut buf) else {
                return 0;
            };
            for &v in &buf[..n] {
                if skip > 0 {
                    skip -= 1;
                    continue;
                }
                let sample = (v * 32768.).round().clamp(-32768., 32767.) as i16;
                output[written] = (sample as f64 * 0.251188643150958).round() as i16;
                written += 1;
                if written == frames {
                    return 1;
                }
            }
            block = &block[2 + size..];
        }
    }
    0
}

mod parking;
