# Schmekerezada - superfast Linux/Windows console tool to sort lines, internally
Homepage: http://www.sanmayce.com/Schmekeriada/

Also Quicksort 'Magnetica' visualized:
https://youtu.be/uDLOYkWPVSY

In the tar package there are full C sourcecode and the speed showdown logs between sort (GNU coreutils) 9.1 and Schmekerezada_(2023-Jul-10).
In short, when sorting in-memory (i.e. not stressing virtual memory), 'Schmekerezada' is faster than 'sort'.

![Schmekerezada](https://github.com/Sanmayce/Schmekeriada/assets/14062548/0e499126-d963-4fc7-8eaa-6f5b5fe03c2e)

One of the benchmarks - sorting Linux kernel 38.9/33.1=1.17x faster than 'sort' on a "weak-n-old" educational laptop with Celeron N4100:

```
Machine:
Laptop Thinkpad 11e gen5, 4 cores/threads.

Partition in use:
Filesystem     Type  Size  Used Avail Use% Mounted on
/dev/nvme0n1p2 ext4  875G  567G  264G  69% /

Locale:
LC_ALL=C

 Performance counter stats for './Schmekerezada_CLANG_16.0.1_SSE4.2_TetraThread.elf linux-6.1.38.tar':

          60188.79 msec task-clock                       #    1.815 CPUs utilized             
              2367      context-switches                 #   39.326 /sec                      
                20      cpu-migrations                   #    0.332 /sec                      
            733279      page-faults                      #   12.183 K/sec                     
      136488603825      cycles                           #    2.268 GHz                         (57.12%)
       65342898585      instructions                     #    0.48  insn per cycle              (71.42%)
       13854546733      branches                         #  230.185 M/sec                       (71.42%)
         442781547      branch-misses                    #    3.20% of all branches             (71.44%)
       14868989544      L1-dcache-loads                  #  247.039 M/sec                       (71.45%)
   <not supported>      L1-dcache-load-misses                                                 
        1124502711      LLC-loads                        #   18.683 M/sec                       (71.44%)
         433726013      LLC-load-misses                  #   38.57% of all LL-cache accesses    (57.13%)

      33.153667384 seconds time elapsed

      52.500108000 seconds user
       6.000191000 seconds sys

 Performance counter stats for 'sort -o Linuxsort linux-6.1.38.tar --parallel=4 -T ./':

          72840.58 msec task-clock                       #    1.871 CPUs utilized             
              5032      context-switches                 #   69.082 /sec                      
               125      cpu-migrations                   #    1.716 /sec                      
            768074      page-faults                      #   10.545 K/sec                     
      165111578337      cycles                           #    2.267 GHz                         (57.14%)
      102796467972      instructions                     #    0.62  insn per cycle              (71.43%)
       21511871163      branches                         #  295.328 M/sec                       (71.41%)
         451366228      branch-misses                    #    2.10% of all branches             (71.43%)
       29825878712      L1-dcache-loads                  #  409.468 M/sec                       (71.44%)
   <not supported>      L1-dcache-load-misses                                                 
        1296854629      LLC-loads                        #   17.804 M/sec                       (71.44%)
         276985676      LLC-load-misses                  #   21.36% of all LL-cache accesses    (57.14%)

      38.933277562 seconds time elapsed

      55.537844000 seconds user
      15.226412000 seconds sys
```

The full benchmark script, 'bench_PARAMETER.sh':
```
#sudo mkdir /tmp/ramdisk
#sudo chmod 777 /tmp/ramdisk
#sudo mount -t tmpfs -o size=32G myramdisk /tmp/ramdisk
#sudo umount /tmp/ramdisk/

cat /proc/version
echo
sudo fdisk -l
echo
lsblk -o NAME,FSTYPE,SIZE,MOUNTPOINT,MODEL,LABEL
echo
df -h -T
echo
echo Partition in use:
df -hT .
echo
echo performance | tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor
cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor
echo
lscpu
echo
free -h
echo
#[root@kaze Schmekerezada]# swapon -a
#[root@kaze Schmekerezada]# swapon --show
#NAME      TYPE        SIZE USED PRIO
#/dev/sdb2 partition 128.8G   0B   -2
#[root@kaze Schmekerezada]# swapoff -a
#[root@kaze Schmekerezada]# swapon --show
#[root@kaze Schmekerezada]# 

echo Enabling swap...
swapon -a
echo Swap status:
swapon --show
echo
export LC_ALL='C'
locale
echo $LC_ALL

cp "$1" /dev/null
date +%T
perf stat -d ./Schmekerezada_CLANG_16.0.1_SSE4.2_TetraThread.elf "$1"
sha1sum Schmekeriada.txt 
perf stat -d ./Schmekerezada_GCC_13.0.1_SSE4.2_TetraThread.elf "$1"
date +%T
#/bin/time -v ./Schmekeriada_GCC_12.1.1_TetraThread.elf "$1"
sort --version
date +%T
perf stat -d sort -o Linuxsort "$1" --parallel=4 -T ./
date +%T
#/bin/time -v sort -o Linuxsort "$1" --parallel=4 -T ./
sha1sum Schmekeriada.txt 
sha1sum Linuxsort
date +%T
perf stat -d sort -o Linuxsort "$1" --parallel=16 -T ./
date +%T
#/bin/time -v sort -o Linuxsort "$1" --parallel=16 -T ./
rm Schmekeriada.txt 
rm Linuxsort
```

On SATA SSD it is even faster, up to 44%:
```
sort_vs_Schmekerezada.sh:

#   _________        .__                       __                                               .___        
#  /   _____/  ____  |  |__    _____    ____  |  | __  ____ _______   ____  _____________     __| _/_____   
#  \_____  \ _/ ___\ |  |  \  /     \ _/ __ \ |  |/ /_/ __ \\_  __ \_/ __ \ \___   /\__  \   / __ | \__  \  
#  /        \\  \___ |   Y  \|  Y Y  \\  ___/ |    < \  ___/ |  | \/\  ___/  /    /  / __ \_/ /_/ |  / __ \_
# /_______  / \___  >|___|  /|__|_|  / \___  >|__|_ \ \___  >|__|    \___  >/_____ \(____  /\____ | (____  /
#         \/      \/      \/       \/      \/      \/     \/             \/       \/     \/      \/      \/ 

if [ ! -f "./30000000.KnightTours.txt" ]; then
sh GENERATE_Xmillion_Knight-Tours.sh 30000000
fi
sh bench_PARAMETER.sh linux-6.1.38.tar
sh bench_PARAMETER.sh www.ncbi.nlm.nih.gov_genome_guide_human_GRCh38_latest_genomic.fna
sh bench_PARAMETER.sh Fedora-Workstation-Live-x86_64-38-1.6.iso
sh bench_PARAMETER.sh 30000000.KnightTours.txt

#-rwxrwxrwx. 1 kaze kaze 1359441920 Jul 11 14:53 linux-6.1.38.tar
#-rwxrwxrwx. 1 kaze kaze 3313061631 Apr  8  2022 www.ncbi.nlm.nih.gov_genome_guide_human_GRCh38_latest_genomic.fna
#-rwxrwxrwx. 1 kaze kaze 2099451904 Jul 11 17:35 Fedora-Workstation-Live-x86_64-38-1.6.iso
#-rwxrwxrwx. 1 kaze kaze 3870000000 Jul 12 01:33 30000000.KnightTours.txt

# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# |        \ Corpus Name             |              linux-6.1.38.tar |              Human_Genome_DNA |      30000000.KnightTours.txt | Fedora-Workstat...-38-1.6.iso |
# |        \ Corpus Size in Bytes    |                 1,359,441,920 |                 3,313,061,631 |                 3,870,000,000 |                 2,099,451,904 |
# | Sorter \ Corpus Size in Lines    |                    35,585,653 |                    40,902,071 |                    30,000,000 |                     8,189,810 |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | sort v9.0 --parallel=4 -T ./     |  99,472,516,848 instructions  | 128,285,206,805 instructions  | 109,679,415,651 instructions  |  27,716,611,486 instructions  |
# |                                  |  21,494,037,021 branches      |  27,548,013,135 branches      |  23,469,594,117 branches      |   5,918,985,732 branches      |
# |                                  |     461,065,737 branch-misses |     579,823,078 branch-misses |     156,337,384 branch-misses |     166,284,942 branch-misses |
# |                                  |            20.5 seconds       |            42.9 seconds       |            29.8 seconds       |            13.0 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | sort v9.0 --parallel=16 -T ./    |  99,826,000,759 instructions  | 128,975,431,969 instructions  | 106,611,922,490 instructions  |  30,359,262,417 instructions  |
# |                                  |  21,496,860,784 branches      |  27,614,861,865 branches      |  22,799,055,675 branches      |   6,494,585,359 branches      |
# |                                  |     465,714,553 branch-misses |     587,152,024 branch-misses |     169,894,912 branch-misses |     176,038,949 branch-misses |
# |                                  |            20.1 seconds       |            39.7 seconds       |            30.1 seconds       |            13.4 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | Schmekerezada_CLANG_16.0.1 (v19) |  64,682,963,173 instructions  | 104,566,733,962 instructions  | 135,489,760,619 instructions  |  37,726,691,231 instructions  |
# |                                  |  13,770,680,866 branches      |  22,623,299,550 branches      |  31,235,409,067 branches      |   9,080,478,581 branches      |
# |                                  |     423,462,180 branch-misses |     571,367,377 branch-misses |     521,102,315 branch-misses |     120,282,275 branch-misses |
# |                                  |            14.6 seconds       |            30.5 seconds       |            24.3 seconds       |             9.8 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | Schmekerezada_GCC_13.0.1 (v19)   |  73,570,739,976 instructions  | 120,331,569,174 instructions  | 146,686,441,751 instructions  |  42,112,144,823 instructions  |
# |                                  |  14,652,384,005 branches      |  24,465,263,549 branches      |  33,075,459,615 branches      |   9,627,303,775 branches      |
# |                                  |     421,083,216 branch-misses |     568,237,768 branch-misses |     523,361,025 branch-misses |     121,180,507 branch-misses |
# |                                  |            19.5 seconds       |            37.8 seconds       |            32.3 seconds       |            14.7 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# Note1: The benchmark is in 'performance' mode as superuser;
# Note2: Linux version 5.18.15-200.fc36.x86_64 (mockbuild@bkernel01.iad2.fedoraproject.org) (gcc (GCC) 12.1.1 20220507 (Red Hat 12.1.1-1), GNU ld version 2.37-27.fc36) #1 SMP PREEMPT_DYNAMIC Sun Jul 31 21:30:34 UTC 2022
# Note3: Testmachine: Laptop i5-7200U CPU, 3.1GHz max turbo 2cores/4threads, L1d: 64 KiB (2 instances), L1i: 64 KiB (2 instances), L2: 512 KiB (2 instances), L3: 3 MiB (1 instance), 36GB DDR4 2133MT/s, running Fedora 36;
# Note4: Schmekerezada is tetrathreaded;
# Note5: The current drive: SSD SATA KINGSTON SKC6001024G (1GB cache);
# Note6a: Partition in use:
# Note6b: Filesystem     Type  Size  Used Avail Use% Mounted on
# Note6c: /dev/sdb1      ext4  331G  226G   89G  72% /
# Note7: LC_ALL=C locale was used for sort;
# Note8: After sorting, checking the sha1sum for both outputs - they all matched;
# Note9: CLANG compiler is significantly better than GCC, too many times;
# NoteA: The KT_30M corpus is of fixed-line size - 128 bytes each line - all lines unique, here the LittleEndian-To-BigEndian technique pays off;
# NoteB: The time statistics (wall clock) are reported by Linuxâ€™ perf;
# NoteC: It is worth mentioning that CLANG executable is executed before GCC counterpart, it means possible caching of the whole file is more likely for the latter.
# 
# So, cumulatively:
# 14.6+30.5+24.3+9.8=79.2 seconds
# 20.1+39.7+30.1+13.4=103.3 seconds
# Schmekerezada (compiled with CLANG) is only 103.3/79.2=1.30x or 30% faster than GNUsort 16threads, cold shower for those who (like me) underestimated Mergesort's parallelizability.

# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# |        \ Corpus Name             |              linux-6.1.38.tar |              Human_Genome_DNA |      30000000.KnightTours.txt | Fedora-Workstat...-38-1.6.iso |
# |        \ Corpus Size in Bytes    |                 1,359,441,920 |                 3,313,061,631 |                 3,870,000,000 |                 2,099,451,904 |
# | Sorter \ Corpus Size in Lines    |                    35,585,653 |                    40,902,071 |                    30,000,000 |                     8,189,810 |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | sort v9.1 --parallel=4 -T ./     | 102,796,467,972 instructions  | 145,940,013,705 instructions  | 134,526,463,714 instructions  |  32,039,863,819 instructions  |
# |                                  |  21,511,871,163 branches      |  30,368,703,735 branches      |  27,618,897,382 branches      |   6,671,955,880 branches      |
# |                                  |     451,366,228 branch-misses |     646,691,572 branch-misses |     248,678,541 branch-misses |     182,670,430 branch-misses |
# |                                  |            38.9 seconds       |            89.6 seconds       |           101.2 seconds       |            22.6 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | sort v9.1 --parallel=16 -T ./    |  95,974,435,959 instructions  | 139,181,029,596 instructions  | 121,021,375,460 instructions  |  43,584,980,865 instructions  |
# |                                  |  20,010,961,812 branches      |  28,921,319,248 branches      |  24,752,255,755 branches      |   9,001,685,334 branches      |
# |                                  |     457,525,469 branch-misses |     638,439,543 branch-misses |     252,280,650 branch-misses |     251,235,618 branch-misses |
# |                                  |            34.6 seconds       |            76.0 seconds       |            97.7 seconds       |            31.6 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | Schmekerezada_CLANG_16.0.1 (v19) |  65,342,898,585 instructions  | 106,570,792,202 instructions  | 137,387,012,432 instructions  |  38,298,101,683 instructions  |
# |                                  |  13,854,546,733 branches      |  22,916,875,802 branches      |  31,582,212,549 branches      |   9,150,687,078 branches      |
# |                                  |     442,781,547 branch-misses |     565,776,851 branch-misses |     518,222,887 branch-misses |     125,573,907 branch-misses |
# |                                  |            33.1 seconds       |            61.4 seconds       |            50.7 seconds       |            20.9 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# | Schmekerezada_GCC_13.0.1 (v19)   |  75,034,087,501 instructions  | 123,284,759,010 instructions  | 150,447,993,706 instructions  |  43,962,088,192 instructions  |
# |                                  |  14,933,728,465 branches      |  25,022,793,479 branches      |  33,785,964,900 branches      |   9,980,116,461 branches      |
# |                                  |     436,610,153 branch-misses |     566,297,480 branch-misses |     545,784,186 branch-misses |     127,345,641 branch-misses |
# |                                  |            35.2 seconds       |            65.4 seconds       |            52.7 seconds       |            23.3 seconds       |
# +----------------------------------+-------------------------------+-------------------------------+-------------------------------+-------------------------------+
# Note1: The benchmark is in 'performance' mode as superuser;
# Note2: Linux version 6.2.12-300.fc38.x86_64 (mockbuild@54604edad16f4e818e702bda973f7473) (gcc (GCC) 13.0.1 20230401 (Red Hat 13.0.1-0), GNU ld version 2.39-9.fc38) #1 SMP PREEMPT_DYNAMIC Thu Apr 20 23:05:25 UTC 2023
# Note3: Testmachine: Laptop Thinkpad 11e, Celeron N4100 CPU, 2.4GHz max turbo 4cores/4threads, L1d: 96 KiB (4 instances), L1i: 128 KiB (4 instances), L2: 4 MiB (1 instance), 8GB DDR4 2400MT/s, running Fedora 38;
# Note4: Schmekerezada is tetrathreaded;
# Note5: The current drive: SSD nvme 1TB TS1TMTE400S (DRAM-less cache);
# Note6a: Partition in use:
# Note6b: Filesystem     Type  Size  Used Avail Use% Mounted on
# Note6c: /dev/nvme0n1p2 ext4  875G  567G  264G  69% /
# Note7: LC_ALL=C locale was used for sort;
# Note8: After sorting, checking the sha1sum for both outputs - they all matched;
# Note9: CLANG compiler is significantly better than GCC, too many times;
# NoteA: The KT_30M corpus is of fixed-line size - 128 bytes each line - all lines unique, here the LittleEndian-To-BigEndian technique pays off;
# NoteB: The time statistics (wall clock) are reported by Linuxâ€™ perf;
# NoteC: It is worth mentioning that CLANG executable is executed before GCC counterpart, it means possible caching of the whole file is more likely for the latter.
# 
# So, cumulatively:
# 33.1+61.4+50.7+20.9=166.1 seconds
# 34.6+76.0+97.7+31.6=239.9 seconds
# Schmekerezada (compiled with CLANG) is only 239.9/166.1=1.44x or 44% faster than GNUsort 16threads, cold shower for those who (like me) underestimated Mergesort's parallelizability.
```

The benefits (compared to Windows' sort and Linux' sort) are:
- 100% FREE sourcecode, no licenses and shenanigans;
- Faster than both, see 'log_su_Intel_Celeron_N4100_Cores-4.txt';
- Neither of both are really cross-platform, no binaries (counterparts) found on the net that are transparently usable;
- Good starting point/playground for C coders.

Enfun!  
2023-Jul-12,  
Sanmayce

The quest for Fastest Quicksort C function (scalar or/and vector) continues...

Here comes Charlatana v28...
(the more proper spelling is German Scharlatana, meaning Tricksteress)

<img width="1079" height="1795" alt="Quicksort_says_v28 pdf" src="https://github.com/user-attachments/assets/fc4a375b-492e-4653-acf7-83877ea9cac9" />

The new exciting news is:

- much more utilization of the CPU - the threading is dynamic (uses as many threads as there are present);

- the branchless partitioning (the slowest part within the Quicksort - the timeeater) via AVX2 was achieved;

- AVX512 is also added to the toolbox, reaching screaming speeds, like 114 million Keys-Per-Second which is 28.8 seconds for Human genome, on a laptop.

So glad to share my latest co-work with Gemini AI, yes, Google's coding assistant is more than superinstrumental, in fact, it did the breakthrough I failed to do, namely to implement the UQWORD i.e. uint64_t sorting using AVX2 vectors, (in AVX512 the task is much more simplified). The problem in AVX2 instruction set was the lack of comparator for unsigned, it was only implemented by Intel engineers for signed, lazy-lazy.
Two years ago, I struggled for two weeks and wrote the counterpart (C sourcecode included in the package as 'Charlatana_v1') myself, but the code was so slow that nearly saddened me, great example/exercise in vector coding, though. Gemini stepped in with a hack that solved the dozens of intrinsics and switches.
Now, the great news - the fastest on Internet AVX2 sorter for uint64_t keys comes here, battletested and benchmarked. It is in form of two .h (C headers) files, one for AVX2, the other for AVX512.

Nowadays, the fastest machine that I own is the 'Superpraseto/Suprapig' laptop Dell Precision 7560, i7-11850H (AVX512), 16 threads, 4x32GB DDR4 3200MHz, rank2, running Fedora Linux 42.

The latest C compilers were used, GCC v15.2.1 and CLANG v20.1.8, to my surprise GCC generated definitely faster code,usually CLANG is better, hmm, something to write CLANG maintainers about...

```
// Quicksort 'Charlatana_UQWORD_AVX2' vs qsort():
// Bottomline first: Quicksort 'Charlatana_UQWORD_AVX2' is 100,548,436 KPS / 9,675,092 KPS = 10.39x faster than qsort().
// Testmachine: Laptop Dell Precision 7560, Core i7-11850H (Tiger Lake-H). 128GB DDR4 3200MHz, OS: Fedora Linux 42
// Testcorpus: Human Genome (sorting all 8 bytes long chuncks - BBs - BuildingBlocks)
// +----------------------------------------+------[ SORTED ]-+--------+-------------------------------------------------+
// | Sort Function, (Compiler)              | Keys-Per-Second |   Time |                    Giga-Instructions-Per-Second |
// +----------------------------------------+-----------------+--------+-------------------------------------------------+
// | Charlatana_UQWORD_AVX512, GCC 15.2.1   | 114,867,502 KPS |  28.8s |   415,877,653,143i/ 28.8s = 14,440,196,289 GIPS |
// | Charlatana_UQWORD_AVX2, GCC 15.2.1     | 100,548,436 KPS |  32.9s |   933,123,132,569i/ 32.9s = 28,362,405,245 GIPS |
// | Charlatana_UQWORD_AVX512, CLANG 20.1.8 |  98,404,826 KPS |  33.6s |   945,379,013,838i/ 33.6s = 28,136,280,173 GIPS |
// | Charlatana_UQWORD_AVX2, CLANG 20.1.8   |  87,842,997 KPS |  37.7s | 1,314,843,354,298i/ 37.7s = 34,876,481,546 GIPS |
// | qsort(),GCC 15.2.1                     |   9,675,092 KPS | 342.4s | 2,642,946,084,482i/342.4s =  7,718,884,592 GIPS |
// | qsort(),CLANG 20.1.8                   |   8,881,970 KPS | 373.0s | 2,408,798,523,104i/373.0s =  6,457,904,887 GIPS |
// +----------------------------------------+-----------------+--------+-------------------------------------------------+
// Note1: Memory footprint is 29,120,748 KB, meaning 32GB RAM are needed.
// Note2: The third Performance statistic, GIPS, is not telling well how fast the compiled-function is, the KPS is the "story teller".
// Note3: The CPU utilization is quite qood (FOR VECTOR CODE), "8.960 CPUs utilized", for the TOP (GCC) result.
// Note4: The testfile is highly redundant (971:1), unique UQWORD-wise, "Unique keys: 3,411,451", that is 3,313,061,624 non-Unique : 3,411,451 Unique.
// Note5: Just wanted to see the single-threaded Charlatana_UQWORD_AVX2 what delivers, "Total Performance: 36,650,159 keys-per-second", i.e. 3x slower it is.
```

So, the full package with the sourcecode is downloadable (no licenses, 100% FREE) at:
​https://drive.google.com/file/d/1uFYMDxwRvIIDbmowc4kwYBNw-2WpLgeD/view?usp=sharing​​​

For those who wonder what is the fuss about, this function is the go-to when 64bit pointers are to be sorted. Even more so for 128bit hashes (have it already, it handles 16 bytes in memcmp() style) which form the buckets for deduplication and such tasks/speedups.

Enfun!  
2026-Mar-18,  
Sanmayce

    
Benchmark 'Schmekeriada' - the sorting lines showdown, in performance mode as superuser with highest niceness...

Testmachine: laptop Dell Precision 7560
CPU: i7-11850H 8/16 Cores/Threads
Caches (sum of all): L1d: 384 KiB (8 instances); 256 KiB (8 instances); 10 MiB (8 instances); 24 MiB (1 instance)
RAM: DDR4 4x(32 GB); Form Factor: SODIMM; Rank: 2; Configured Memory Speed: 3200 MT/s
OS: Linux Fedora 42

Testfile: linux-7.3.8.tar, 1,720,279,040 bytes; 43,902,765 lines; longest line: 357,865
```
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada2                             |      1.84 |            12.3 |     4,754,332 KB |
| Schmekerezada3 (2-way)                     |      1.91 |            13.2 |     4,390,836 KB |
| clickhouse-common-static-26.10.30.10-amd64 |      3.48 |             4.8 |     4,272,184 KB |
| Schmekerezada1                             |      6.45 |             7.1 |     4,047,064 KB |
| sort (GNU 9.6)                             |      7.91 |             5.2 |     8,540,632 KB |
+--------------------------------------------+-----------+-----------------|------------------+
```
Testfile: github.com_WorkingRobot_OodleUE_OodleUE-2026-06-04-1357.tar, 5,909,063,680 bytes; 33,250,816 lines; longest line: 753,649
```
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (2-way)                     |      2.59 |            14.3 |    12,322,488 KB |
| Schmekerezada2                             |      3.10 |            11.4 |    12,589,348 KB |
| clickhouse-common-static-26.10.30.10-amd64 |      6.75 |             4.1 |    12,366,860 KB |
| sort (GNU 9.6)                             |     11.41 |             3.6 |    10,966,820 KB |
| Schmekerezada1                             |     11.71 |             4.1 |    12,061,676 KB |
+--------------------------------------------+-----------+-----------------|------------------+
```
Testfile: grokipedia_scrape.ndjson, 68,813,997,308 bytes; 883,858 lines; longest line: 2,137,558
```
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (2-way)                     |     27.31 |             8.1 |   125,761,064 KB |
| sort (GNU 9.6)                             |    103.43 |             0.4 |    67,311,924 KB |
| Schmekerezada1                             |    103.81 |             0.9 |   100,225,432 KB |
| Schmekerezada2                             |    108.69 |             2.2 |   125,673,020 KB |
| clickhouse-common-static-26.10.30.10-amd64 |                          MEMORY_LIMIT_EXCEEDED |
+--------------------------------------------+-----------+-----------------|------------------+
```
Testfile: hits_100m_obfuscated_v1.tsv, 74,515,746,694 bytes; 100,000,000 lines; longest line: 13,281
```
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (2-way)                     |     38.05 |             8.1 |   125,742,180 KB |
| clickhouse-common-static-26.10.30.10-amd64 |    111.10 |             2.6 |   127,471,184 KB |
| Schmekerezada2                             |    114.88 |             4.2 |   125,920,356 KB |
| Schmekerezada1                             |    153.94 |             2.2 |    95,879,936 KB |
| sort (GNU 9.6)                             |    237.54 |             1.2 |    88,395,212 KB |
+--------------------------------------------+-----------+-----------------|------------------+
```
Note1:
Schmekerezada1 = Schmekeriada_fix_GCC_15.2.1_mmap_niftyTASK.elf
Schmekerezada2 = Schmekeriada2_GCC_15.2.1.elf
Schmekerezada3 = Schmekeriada2_simple_256buckets_GCC_15.2.1_mmap_mmap.elf
    
Note2:
The line that executes ClickHouse:
./clickhouse-common-static-26.10.30.10-amd64 local --max_threads 8 --query "SELECT line FROM file('"$1"', LineAsString) ORDER BY line FORMAT LineAsString" --progress> sorted1
    
Note3:
The line that executes GNU sort:
sort --parallel=16 -T ./ -o
    
Note4:
SchmekerezadaIII is a gem - only 221 lines of C code.
    
Enfun!   
2026-Dec-16,   
KaZe
