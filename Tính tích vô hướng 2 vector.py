import time
import math
import random
from multiprocessing import Pool

# ---------------------------------------------------------
# 2. CÀI ĐẶT TUẦN TỰ (Phiên bản chuẩn để đối chiếu)
# ---------------------------------------------------------
def dot_product_sequential(A: list[float], B: list[float]) -> float:
    total = 0.0
    for a, b in zip(A, B):
        total += a * b
    return total


# ---------------------------------------------------------
# 4. CÀI ĐẶT SONG SONG (Mô hình PCAM với multiprocessing)
# ---------------------------------------------------------
# Hàm tác vụ cục bộ (Worker) xử lý một đoạn chỉ số (chunk)
def _partial_dot_product(args: tuple[list[float], list[float]]) -> float:
    sub_A, sub_B = args
    local_sum = 0.0
    for a, b in zip(sub_A, sub_B):
        local_sum += a * b
    return local_sum

def dot_product_parallel(A: list[float], B: list[float], num_processes: int) -> float:
    n = len(A)
    if n == 0:
        return 0.0
    if num_processes <= 1 or n < num_processes:
        return dot_product_sequential(A, B)

    # Bước Agglomeration & Mapping: Chia tĩnh miền chỉ số thành các đoạn đều nhau
    chunk_size = math.ceil(n / num_processes)
    chunks = [
        (A[i : i + chunk_size], B[i : i + chunk_size])
        for i in range(0, n, chunk_size)
    ]

    # Thực thi song song trên Pool tiến trình và gộp tổng cục bộ (Reduction)
    with Pool(processes=num_processes) as pool:
        partial_sums = pool.map(_partial_dot_product, chunks)

    return sum(partial_sums)


# ---------------------------------------------------------
# HÀM HỖ TRỢ KIỂM TRA SAI SỐ SỐ THỰC
# ---------------------------------------------------------
def is_close(a: float, b: float, rel_tol: float = 1e-9, abs_tol: float = 1e-12) -> bool:
    return math.isclose(a, b, rel_tol=rel_tol, abs_tol=abs_tol)


# ---------------------------------------------------------
# 5. KIỂM THỬ & 6. THỰC NGHIỆM
# ---------------------------------------------------------
if __name__ == "__main__":
    print("=== PHAN 1: KIEM THU TINH DUNG DAN ===")
    test_sizes = [0, 1, 5, 1000, 100_000]
    for n in test_sizes:
        A = [1.5] * n
        B = [2.0] * n
        s_seq = dot_product_sequential(A, B)
        s_par = dot_product_parallel(A, B, num_processes=4)
        status = "DAT" if is_close(s_seq, s_par) else "SAI"
        print(f"n = {n:<7} | Seq = {s_seq:<12.4f} | Par = {s_par:<12.4f} | Ket qua: {status}")

    # Kiểm thử dữ liệu đặc biệt: vector 0 và vector đan dấu
    n_special = 10_000
    A_zero = [0.0] * n_special
    B_rand = [random.uniform(-10, 10) for _ in range(n_special)]
    assert is_close(dot_product_sequential(A_zero, B_rand), dot_product_parallel(A_zero, B_rand, 4))
    print("Test vector toan 0: DAT")

    A_alt = [1.0 if i % 2 == 0 else -1.0 for i in range(n_special)]
    B_ones = [1.0] * n_special
    assert is_close(dot_product_sequential(A_alt, B_ones), dot_product_parallel(A_alt, B_ones, 4))
    print("Test vector dan dau: DAT")

    print("\n=== PHAN 2: THUC NGHIEM DO HIEU NANG (don vi: giay) ===")
    # Chọn 3 kích thước vector đủ lớn để quan sát rõ chi phí giao tiếp IPC và tính toán
    exp_sizes = [1_000_000, 5_000_000, 10_000_000]
    process_counts = [1, 2, 4, 8]

    for n in exp_sizes:
        # Sinh dữ liệu mẫu
        A = [(i % 100) * 0.01 for i in range(n)]
        B = [((i + 5) % 100) * 0.02 for i in range(n)]

        # Đo thời gian tuần tự
        t0 = time.perf_counter()
        s_seq = dot_product_sequential(A, B)
        t_seq = time.perf_counter() - t0

        print(f"\nKich thuoc n = {n:,} | T_seq = {t_seq:.4f}s")
        for p in process_counts:
            t0 = time.perf_counter()
            s_par = dot_product_parallel(A, B, num_processes=p)
            t_par = time.perf_counter() - t0

            speedup = t_seq / t_par
            efficiency = (speedup / p) * 100.0
            match = "OK" if is_close(s_seq, s_par) else "ERR"

            print(
                f"  So tien trinh P = {p} | T_par = {t_par:.4f}s "
                f"| Speedup = {speedup:.2f}x | Hieu suat = {efficiency:.1f}% | Khop: {match}"
            )