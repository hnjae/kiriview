// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

// Capability implementations behind the allowlisted C++ support boundary.
#[path = "support/apnganimationreader.rs"]
#[expect(
    unreachable_pub,
    clippy::multiple_unsafe_ops_per_block,
    reason = "cxx::bridge generates pub items and multi-operation unsafe blocks inside a private module"
)]
mod apnganimationreader;
#[path = "support/embeddedmetadata.rs"]
#[expect(
    unreachable_pub,
    clippy::multiple_unsafe_ops_per_block,
    reason = "cxx::bridge generates pub items and multi-operation unsafe blocks inside a private module"
)]
mod embeddedmetadata;
#[path = "support/svgrenderer.rs"]
#[expect(
    unreachable_pub,
    clippy::multiple_unsafe_ops_per_block,
    reason = "cxx::bridge generates pub items and multi-operation unsafe blocks inside a private module"
)]
mod svgrenderer;
#[path = "support/thumbnailcache.rs"]
#[expect(
    unreachable_pub,
    clippy::multiple_unsafe_ops_per_block,
    clippy::allow_attributes,
    reason = "cxx::bridge generates pub items and multi-operation unsafe blocks inside a private module, and rejects #[expect] on bridge declarations"
)]
mod thumbnailcache;
#[path = "support/ziparchivereader.rs"]
#[expect(
    unreachable_pub,
    clippy::multiple_unsafe_ops_per_block,
    clippy::unnecessary_box_returns,
    reason = "cxx::bridge generates pub items and multi-operation unsafe blocks inside a private module, and passes opaque types only in a Box"
)]
mod ziparchivereader;
