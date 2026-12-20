/* Shared responsive helpers for all Web UI pages.
 * Included from pages.h before the per-page templates.
 * NOTE: keep this macro free of '%' characters — SCAN_PAGE is used as a
 * printf format string and the macro is pasted into it. */
#pragma once

#define PAGE_COMMON_CSS "\
* { box-sizing: border-box; }\
html { -webkit-text-size-adjust: 100%; }\
body { overflow-wrap: break-word; }\
img { max-width: 100%; height: auto; }\
.page-header { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 0.5rem; margin-bottom: 0.5rem; }\
.page-title { display: flex; align-items: center; gap: 0.75rem; min-width: 0; }\
.page-title a { display: inline-flex; flex-shrink: 0; }\
.page-title img, .page-header img.logo { width: 56px; height: 56px; border: none; }\
.page-header h1 { margin: 0; min-width: 0; overflow-wrap: anywhere; }\
.table-wrap { width: 100%; overflow-x: auto; -webkit-overflow-scrolling: touch; margin: 1rem 0; }\
.table-wrap .data-table { margin: 0; }\
.data-table td.wrap { white-space: normal; overflow-wrap: anywhere; min-width: 120px; max-width: 220px; }\
.form-table { width: 100%; border-collapse: collapse; }\
.form-table td { vertical-align: top; }\
input, select, textarea, button { max-width: 100%; }\
code { overflow-wrap: anywhere; }\
.modal-box { width: calc(100% - 2rem); max-width: 400px; }\
@media (max-width: 640px) {\
body { padding: 0.5rem !important; }\
#container { width: 100% !important; max-width: 100% !important; padding: 0.9rem !important; border-radius: 12px !important; }\
h1 { font-size: 1.25rem !important; }\
h2 { font-size: 1.05rem !important; }\
.page-title img, .page-header img.logo { width: 40px; height: 40px; }\
.form-table, .form-table tbody, .form-table tr, .form-table td { display: block; width: 100%; }\
.form-table td { padding: 0.15rem 0 !important; text-align: left !important; }\
.form-table td:first-child { width: 100% !important; text-align: left !important; padding: 0.45rem 0 0.15rem !important; font-size: 0.85rem !important; }\
.form-table input[type='text'], .form-table input[type='password'], .form-table input[type='number'], .form-table select, .form-table textarea { width: 100% !important; }\
input[type='text'], input[type='password'], input[type='number'], select, textarea { font-size: 16px !important; }\
input[type='text'], input[type='password'], input[type='number'], select { min-height: 44px; }\
.ok-button, .red-button, .nav-button, .nav-link, .connect-button, .select-button, .green-button, .orange-button { min-height: 38px; }\
.red-button, .orange-button, .connect-button, .select-button, .green-button { padding: 0.45rem 0.7rem !important; font-size: 0.8rem !important; }\
.table-wrap .data-table { display: table !important; overflow: visible !important; width: auto !important; min-width: 100%; }\
.data-table th, .data-table td { white-space: nowrap; padding: 0.45rem 0.4rem !important; font-size: 0.8rem !important; }\
.data-table td.wrap { white-space: normal !important; min-width: 110px; max-width: 170px; }\
.status-table td { word-break: break-word; }\
}\
"

/* Same CSS with % doubled, for use inside printf-style templates (SCAN_PAGE). */
#define PAGE_COMMON_CSS_FMT "\
* { box-sizing: border-box; }\
html { -webkit-text-size-adjust: 100%%; }\
body { overflow-wrap: break-word; }\
img { max-width: 100%%; height: auto; }\
.page-header { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 0.5rem; margin-bottom: 0.5rem; }\
.page-title { display: flex; align-items: center; gap: 0.75rem; min-width: 0; }\
.page-title a { display: inline-flex; flex-shrink: 0; }\
.page-title img, .page-header img.logo { width: 56px; height: 56px; border: none; }\
.page-header h1 { margin: 0; min-width: 0; overflow-wrap: anywhere; }\
.table-wrap { width: 100%%; overflow-x: auto; -webkit-overflow-scrolling: touch; margin: 1rem 0; }\
.table-wrap .data-table { margin: 0; }\
.data-table td.wrap { white-space: normal; overflow-wrap: anywhere; min-width: 120px; max-width: 220px; }\
.form-table { width: 100%%; border-collapse: collapse; }\
.form-table td { vertical-align: top; }\
input, select, textarea, button { max-width: 100%%; }\
code { overflow-wrap: anywhere; }\
.modal-box { width: calc(100%% - 2rem); max-width: 400px; }\
@media (max-width: 640px) {\
body { padding: 0.5rem !important; }\
#container { width: 100%% !important; max-width: 100%% !important; padding: 0.9rem !important; border-radius: 12px !important; }\
h1 { font-size: 1.25rem !important; }\
h2 { font-size: 1.05rem !important; }\
.page-title img, .page-header img.logo { width: 40px; height: 40px; }\
.form-table, .form-table tbody, .form-table tr, .form-table td { display: block; width: 100%%; }\
.form-table td { padding: 0.15rem 0 !important; text-align: left !important; }\
.form-table td:first-child { width: 100%% !important; text-align: left !important; padding: 0.45rem 0 0.15rem !important; font-size: 0.85rem !important; }\
.form-table input[type='text'], .form-table input[type='password'], .form-table input[type='number'], .form-table select, .form-table textarea { width: 100%% !important; }\
input[type='text'], input[type='password'], input[type='number'], select, textarea { font-size: 16px !important; }\
input[type='text'], input[type='password'], input[type='number'], select { min-height: 44px; }\
.ok-button, .red-button, .nav-button, .nav-link, .connect-button, .select-button, .green-button, .orange-button { min-height: 38px; }\
.red-button, .orange-button, .connect-button, .select-button, .green-button { padding: 0.45rem 0.7rem !important; font-size: 0.8rem !important; }\
.table-wrap .data-table { display: table !important; overflow: visible !important; width: auto !important; min-width: 100%%; }\
.data-table th, .data-table td { white-space: nowrap; padding: 0.45rem 0.4rem !important; font-size: 0.8rem !important; }\
.data-table td.wrap { white-space: normal !important; min-width: 110px; max-width: 170px; }\
.status-table td { word-break: break-word; }\
}\
"
