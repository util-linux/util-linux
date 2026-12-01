#!/usr/bin/env bash

set -ex

PHASES=(${@:-CONFIGURE MAKE INSTALL CHECK DISTCHECK})
COMPILER="${COMPILER:?}"
COMPILER_VERSION="${COMPILER_VERSION}"
CFLAGS=(-O1 -g -std=c99)
CXXFLAGS=(-O1 -g -std=c++11)
LDFLAGS=()
COVERITY_SCAN_TOOL_BASE="/tmp/coverity-scan-analysis"

# The project is still called "karelzak/util-linux" on Coverity
# so it shouldn't be changed to "util-linux/util-linux"
COVERITY_SCAN_PROJECT_NAME="karelzak/util-linux"

if [[ "$COMPILER" == clang ]]; then
    CC="clang${COMPILER_VERSION:+-$COMPILER_VERSION}"
    CXX="clang++${COMPILER_VERSION:+-$COMPILER_VERSION}"
elif [[ "$COMPILER" == gcc ]]; then
    CC="gcc${COMPILER_VERSION:+-$COMPILER_VERSION}"
    CXX="g++${COMPILER_VERSION:+-$COMPILER_VERSION}"
fi

function coverity_install_script {
    set +x # This is supposed to hide COVERITY_SCAN_TOKEN
    local platform=$(uname)
    local tool_url="https://scan.coverity.com/download/${platform}"
    local tool_archive="/tmp/cov-analysis-${platform}.tgz"

    echo -e "\033[33;1mDownloading Coverity Scan Analysis Tool...\033[0m"
    wget -nv -O $tool_archive $tool_url --post-data "project=$COVERITY_SCAN_PROJECT_NAME&token=$COVERITY_SCAN_TOKEN" || return

    echo -e "\033[33;1mExtracting Coverity Scan Analysis Tool...\033[0m"
    mkdir -p $COVERITY_SCAN_TOOL_BASE
    pushd $COVERITY_SCAN_TOOL_BASE
    tar xzf $tool_archive || return
    popd
    set -x
}

function run_coverity {
    set +x # This is supposed to hide COVERITY_SCAN_TOKEN
    local results_dir="cov-int"
    local tool_dir=$(find $COVERITY_SCAN_TOOL_BASE -type d -name 'cov-analysis*')
    local results_archive="analysis-results.tgz"
    local sha=$(git rev-parse --short HEAD)
    local author_email=$(git log -1 --pretty="%aE")
    local response status_code

    echo -e "\033[33;1mRunning Coverity Scan Analysis Tool...\033[0m"
    COVERITY_UNSUPPORTED=1 $tool_dir/bin/cov-build --dir $results_dir sh -c "make -j && make -j check-programs" || return
    $tool_dir/bin/cov-import-scm --dir $results_dir --scm git --log $results_dir/scm_log.txt || return

    echo -e "\033[33;1mTarring Coverity Scan Analysis results...\033[0m"
    tar czf $results_archive $results_dir || return

    echo -e "\033[33;1mUploading Coverity Scan Analysis results...\033[0m"
    response=$(curl \
               --silent --write-out "\n%{http_code}\n" \
               --form project=$COVERITY_SCAN_PROJECT_NAME \
               --form token=$COVERITY_SCAN_TOKEN \
               --form email=$author_email \
               --form file=@$results_archive \
               --form version=$sha \
               --form description="Daily build" \
               https://scan.coverity.com/builds)
    printf "\033[33;1mThe response is\033[0m\n%s\n" "$response"
    status_code=$(echo "$response" | sed -n '$p')
    if [ "$status_code" != "200" ]; then
        echo -e "\033[33;1mCoverity Scan upload failed: $(echo "$response" | sed '$d').\033[0m"
        return 1
    fi

    echo -e "\n\033[33;1mCoverity Scan Analysis completed successfully.\033[0m"
    set -x
}

for phase in "${PHASES[@]}"; do
    opts=()
    case $phase in
    CONFIGUREFAST)
	opts+=(
	     --disable-poman
	     --disable-asciidoc
	     --disable-gtk-doc
	)
	# fallthrough
	;&
    CONFIGURE)
        opts+=(
            --disable-use-tty-group
            --disable-makeinstall-chown
            --enable-all-programs
        )

        if [[ "$COVERAGE" == "yes" ]]; then
            opts+=(--enable-coverage)
        fi

        if [[ "$SANITIZE" == "yes" ]]; then
            opts+=(--enable-asan --enable-ubsan)
            CFLAGS+=(-fno-omit-frame-pointer)
            CXXFLAGS+=(-fno-omit-frame-pointer)
        else
            opts+=(--enable-werror)
        fi

        if [[ "$COMPILER" == clang* && "$SANITIZE" == "yes" ]]; then
            opts+=(--enable-fuzzing-engine)
            CFLAGS+=(-shared-libasan)
            CXXFLAGS+=(-shared-libasan)
        fi

        if [[ "$HOST_TRIPLET" != "" ]]; then
            opts+=(--host "$HOST_TRIPLET")
        fi

        if [[ "$DYNAMIC_LINKER" != "" ]]; then
            LDFLAGS+=("-Wl,--dynamic-linker=$DYNAMIC_LINKER")
        fi

        git config --global --add safe.directory "$PWD"
        git clean -xdf

        ./autogen.sh
        CC="$CC" CXX="$CXX" CFLAGS="${CFLAGS[@]}" CXXFLAGS="${CXXFLAGS[@]}" LDFLAGS="${LDFLAGS[@]}" ./configure "${opts[@]}"
        ;;
    MAKE)
        make -j"$(nproc)" V=1
        make -j"$(nproc)" V=1 check-programs

        untracked_files="$(git ls-files --others --exclude-standard)"
        if [ -n "$untracked_files" ]; then
                echo "Untracked files"
                echo "$untracked_files"
                exit 1
        fi
        ;;
    INSTALL)
        make install DESTDIR=/tmp/dest
        ;;
    MESONCONF)
        meson -Dwerror=true -Dbuild-all-programs=enabled build
        ;;
    MESONBUILD)
        ninja -C build
        ;;
    MESONSELECTIVE)
        progs=(mount renice setpgid setsid readprofile mkswap)
        opts=(-Dwerror=true -Dbuild-all-programs=disabled
              -Dbuild-libmount=enabled -Dbuild-libblkid=enabled)
        for prog in "${progs[@]}"; do
            opts+=("-Dbuild-$prog=enabled")
        done
        meson setup "${opts[@]}" build-selective
        ninja -C build-selective
        # explicitly enabled programs must not silently drop out
        for prog in "${progs[@]}"; do
            test -x "build-selective/$prog"
        done
        ;;
    CODECHECK)
        make checklibdoc
        make checkxalloc
        make checkcloexec
        make checkcompletion
        make checkmanpage
        ;;
    CHECK)
        if [[ "$SANITIZE" == "yes" ]]; then
            # All the following black magic is to make test/eject/umount work, since
            # eject execl()s the uninstrumented /bin/umount binary, which confuses
            # ASan. The workaround for this is to set $LD_PRELOAD to the ASan's
            # runtime DSO, which works well with gcc without any additional hassle.
            # However, since clang, by default, links ASan statically, we need to
            # explicitly state we want dynamic linking (see -shared-libasan above).
            # That, however, introduces another issue - clang's ASan runtime is in
            # a non-standard path, so all binaries compiled in such way refuse
            # to start. That's what the following blob of code is for - it detects
            # the ASan's runtime path and adds the respective directory to
            # the dynamic linker cache.
            #
            # The actual $LD_PRELOAD sheanigans are done directly in
            # tests/ts/eject/umount.
            asan_rt_name="$(ldd ./kill | awk '/lib.+asan.*.so/ {print $1; exit}')"
            asan_rt_path="$($CC --print-file-name "$asan_rt_name")"
            echo "Detected ASan runtime: $asan_rt_name ($asan_rt_path)"
            if [[ -z "$asan_rt_name" || -z "$asan_rt_path" ]]; then
                echo >&2 "Couldn't detect ASan runtime, can't continue"
                exit 1
            fi

            if [[ "$COMPILER" == clang* ]]; then
                mkdir -p /etc/ld.so.conf.d/
                echo "${asan_rt_path%/*}" > /etc/ld.so.conf.d/99-clang-libasan.conf
                ldconfig
            fi
        fi

        if [[ "$COVERAGE" == "yes" ]]; then
            # Make (almost) everything under current directory readable/writable
            # for everyone to allow gcov to write the .gcda files even with
            # dropped privileges
            find . tests/helpers/ -maxdepth 1 -type d ! -name . ! -name tests \
                                  -exec setfacl -R -m 'd:g::rwX,d:o::rwX' -m 'g::rwX,o::rwX' '{}' \;
            # Make sure we can access $PWD as an unpriv user
            path="$PWD"
            while [[ "$path" != / ]]; do
                chmod o+rx "$path"
                path="$(dirname "$path")"
            done
        fi

        if [[ -f Makefile ]]; then # autotools build
                make checkusage
        fi

        ./tests/run.sh --show-diff

        if [[ "$COVERAGE" == "yes" ]]; then
            # Some sources are compiled more than once with different macros,
            # for example libuuid/src/gen_uuid.c is built into the library and
            # again with -DTEST_PROGRAM for test_uuid_time.  lcov then finds
            # the same function on two different lines and bails out with an
            # 'inconsistent' error, so let's downgrade it to a warning.
            lcov_ign=(--ignore-errors inconsistent)

            lcov "${lcov_ign[@]}" --directory . --capture --initial --output-file coverage.info.initial
            lcov "${lcov_ign[@]}" --directory . --capture --output-file coverage.info.run --no-checksum --rc lcov_branch_coverage=1
            lcov "${lcov_ign[@]}" -a coverage.info.initial -a coverage.info.run --rc lcov_branch_coverage=1 -o coverage.info.raw
            lcov "${lcov_ign[@]}" --extract coverage.info.raw "$(pwd)/*" --rc lcov_branch_coverage=1 --output-file coverage.info
        fi
        ;;
    DISTCHECK)
        make distcheck
        ;;
    COVERITY)
        coverity_install_script
        run_coverity
        ;;

    *)
        echo >&2 "Unknown phase '$phase'"
        exit 1
    esac
done
