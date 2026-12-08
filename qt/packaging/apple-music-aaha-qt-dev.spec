Name:           apple-music-aaha-qt-dev
Version:        0.1.0
Release:        1.git%{source_short}%{?dist}
Summary:        Unofficial CDM-disabled Apple Music Qt shell preview
License:        Apache-2.0
URL:            https://github.com/adamnold/apple-music-aaha
Source0:        apple-music-aaha-qt-dev-source.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  ninja-build
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtwebengine-devel
Requires:       qt6-qtbase%{?_isa}
# Source-reviewed CDM guard is specific to Fedora 45's Qt WebEngine 6.11.2-4.
Requires:       qt6-qtwebengine%{?_isa} = 6.11.2-4.fc45

%global debug_package %{nil}

%description
Local development RPM of an unofficial Qt Widgets and Qt WebEngine shell for
the Apple Music web player. This preview disables Widevine CDM discovery and
does not establish protected playback. Built from Git commit %{source_commit}.

%prep
%setup -q -n apple-music-aaha-qt-dev-source

%build
cmake -S qt -B build/rpm -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=%{_prefix} \
    -DBUILD_TESTING=OFF
cmake --build build/rpm --parallel %{_smp_build_ncpus}

%install
DESTDIR=%{buildroot} cmake --install build/rpm

%files
%license LICENSE
%doc qt/NOTICE
%{_bindir}/apple-music-aaha-qt-dev
%{_datadir}/applications/com.adamandhisagents.applemusic.qtdev.desktop

%changelog
* Tue Dec 08 2026 Adam And His Agents (AAHA) <maintainers@adamandhisagents.com> - 0.1.0-1
- Local CDM-disabled Qt shell preview for owner validation
