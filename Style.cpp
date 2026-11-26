// Style.cpp — La feuille de style CSS du site (couleurs, tailles, mise en page).
//
// Couleurs officielles de l'ENSA Berrechid :
//   #232B5D (bleu marine)  #2998D5 (bleu ciel)  #4A4A4A (gris)  #FFFFFF (blanc)
// Les autres teintes ci-dessous en sont des versions plus claires ou plus foncées.
// Parti pris : un style sobre, « institutionnel » — aplats, filets fins, coins peu arrondis,
// pas d'emojis, pas de dégradés ni d'ombres lumineuses.
#include "Site.hpp"

namespace ensab {

const char* styleSheet() {
    return R"CSS(
:root{
  --navy:#232B5D; --navy-2:#2F3876; --navy-3:#46508F; --navy-deep:#1A2149;
  --blue:#2998D5; --blue-dark:#1F7DB3; --sky:#EAF4FB; --sky-2:#D3E9F7;
  --grey:#4A4A4A; --muted:#6B7280; --white:#FFFFFF;
  --bg:#F4F7FB; --line:#D9E1EC; --line-2:#E9EEF5;
  --red:#B42318; --red-soft:#FDECEA; --green:#17653B; --green-soft:#E6F4EC;
}
*{box-sizing:border-box}
html,body{margin:0}
body{background:var(--bg);color:var(--grey);font:15px/1.55 "Segoe UI",system-ui,-apple-system,Roboto,Arial,sans-serif;-webkit-font-smoothing:antialiased}
a{color:inherit}
button,input,select,textarea{font:inherit}
h1,h2,h3{font-weight:700;color:var(--navy)}
.wrap{max-width:1140px;margin:0 auto;padding:0 20px}

/* ---------- en-tête : barre blanche + bandeau marine ---------- */
.bar{background:var(--white);border-bottom:1px solid var(--line)}
.bar .wrap{display:flex;align-items:center;justify-content:space-between;gap:16px;flex-wrap:wrap;min-height:68px}
.brand{display:flex;align-items:center;gap:12px;text-decoration:none}
.mark{width:40px;height:40px;background:var(--navy);color:var(--white);display:grid;place-items:center;font-weight:800;font-size:19px;letter-spacing:-.5px;border-bottom:4px solid var(--blue);border-radius:3px}
.brand b{display:block;color:var(--navy);font-size:19px;line-height:1.1;letter-spacing:-.2px}
.brand small{display:block;color:var(--muted);font-size:11.5px;letter-spacing:.2px;margin-top:2px}
.nav{display:flex;gap:2px;flex-wrap:wrap;align-items:center}
.nav a{color:var(--navy);text-decoration:none;padding:24px 13px 20px;font-size:14.5px;font-weight:600;border-bottom:4px solid transparent}
.nav a:hover{border-bottom-color:var(--sky-2)}
.nav a.on{border-bottom-color:var(--blue)}
.nav a.cta{background:var(--navy);color:var(--white);padding:9px 16px;margin-left:10px;border-radius:3px;border:0}
.nav a.cta:hover{background:var(--navy-2)}
@media (max-width:760px){.nav a{padding:10px 9px}.nav a.cta{margin-left:0}}

.band{background:var(--navy);color:var(--white);padding:26px 0 56px}
.band h1{margin:0 0 4px;font-size:clamp(21px,3vw,28px);color:var(--white);letter-spacing:-.3px}
.band p{margin:0 0 16px;color:#C5CBE6;font-size:14.5px}
.search{display:flex;align-items:stretch;background:var(--white);border-radius:4px;overflow:hidden}
.search input{flex:1;min-width:0;border:0;outline:0;padding:14px 16px;font-size:16.5px;color:var(--grey);background:transparent}
.search select{border:0;border-left:1px solid var(--line);background:var(--bg);color:var(--navy);padding:0 10px;max-width:220px;outline:0;font-size:14px}
.search button{border:0;background:var(--blue);color:var(--white);font-weight:700;padding:0 28px;cursor:pointer;letter-spacing:.2px}
.search button:hover{background:var(--blue-dark)}
@media (max-width:640px){.search select{display:none}.search button{padding:0 16px}}
.sugg{display:flex;gap:6px 14px;flex-wrap:wrap;margin-top:12px;align-items:center;font-size:13px}
.sugg span{color:#9FA7CF;text-transform:uppercase;letter-spacing:.8px;font-size:11px;font-weight:700}
.sugg a{color:#DCE1F5;text-decoration:none;border-bottom:1px solid var(--navy-3)}
.sugg a:hover{color:var(--white);border-bottom-color:var(--blue)}

/* ---------- mise en page ---------- */
main{margin-top:-30px;padding-bottom:44px}
.grid{display:grid;grid-template-columns:minmax(0,1fr) 300px;gap:22px;align-items:start}
@media (max-width:900px){.grid{grid-template-columns:1fr}}
section,aside{min-width:0}
.panel{background:var(--white);border:1px solid var(--line);border-radius:6px;padding:20px 22px}
.panel + .panel{margin-top:16px}
.panel h2{margin:0 0 6px;font-size:20px;letter-spacing:-.2px}
.panel h3{margin:0 0 4px;font-size:15.5px}
.panel.top{border-top:4px solid var(--navy)}
.muted{color:var(--muted)}
.small{font-size:13px}
.side{display:grid;gap:16px}
.side p{margin:4px 0 12px;color:var(--muted);font-size:13px}
.side .panel + .panel{margin-top:0}
.label{display:block;font-size:11.5px;font-weight:700;letter-spacing:.9px;text-transform:uppercase;color:var(--blue-dark);margin-bottom:6px}
.btn{display:inline-block;border:0;background:var(--blue);color:var(--white);font-weight:700;border-radius:3px;padding:10px 20px;text-decoration:none;cursor:pointer}
.btn:hover{background:var(--blue-dark)}
.btn.navy{background:var(--navy)}
.btn.navy:hover{background:var(--navy-2)}
.btn.ghost{background:var(--white);color:var(--navy);border:1px solid var(--navy)}
.btn.ghost:hover{background:var(--sky)}
.btn.block{display:block;text-align:center}
.actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:14px}

/* ---------- rubriques ---------- */
.cats{display:grid;grid-template-columns:repeat(auto-fill,minmax(200px,1fr));gap:10px;margin-top:14px}
.cat{display:block;background:var(--white);border:1px solid var(--line);border-left:4px solid var(--navy);border-radius:3px;padding:11px 14px;text-decoration:none}
.cat:hover{border-left-color:var(--blue);background:var(--sky)}
.cat b{display:block;color:var(--navy);font-size:14.5px;line-height:1.3}
.cat small{color:var(--muted);font-size:12.5px}

/* ---------- deux services mis en avant ---------- */
.services{display:grid;grid-template-columns:1fr 1fr;gap:16px;margin-bottom:16px}
@media (max-width:760px){.services{grid-template-columns:1fr}}
.service{background:var(--white);border:1px solid var(--line);border-top:4px solid var(--blue);border-radius:6px;padding:18px 20px}
.service.alt{border-top-color:var(--navy)}
.service h2{margin:0 0 2px;font-size:18px}
.service .sub{margin:0 0 12px;color:var(--muted);font-size:13.5px}
.mini{display:flex;justify-content:space-between;gap:10px;padding:9px 0;border-top:1px solid var(--line-2);text-decoration:none;font-size:14px}
.mini:hover b{color:var(--blue-dark)}
.mini b{color:var(--navy);font-weight:600}
.mini span.r{flex:none;color:var(--navy);font-weight:700;white-space:nowrap}
.mini small{display:block;color:var(--muted);font-size:12.5px}
.service .more{display:inline-block;margin-top:10px;color:var(--blue-dark);font-weight:700;text-decoration:none;font-size:14px}
.service .more:hover{text-decoration:underline}

/* ---------- clubs ---------- */
.clubs{display:grid;grid-template-columns:repeat(auto-fill,minmax(210px,1fr));gap:10px;margin-top:14px}
.club{display:block;border:1px solid var(--line);border-left:4px solid var(--blue);background:var(--white);border-radius:3px;padding:10px 12px;text-decoration:none}
.club:hover{background:var(--sky)}
.club b{display:block;color:var(--navy);font-size:14px}
.club small{color:var(--muted)}

/* ---------- résultats ---------- */
.count{font-size:24px;font-weight:700;margin:0;color:var(--navy)}
.count small{font-size:14.5px;color:var(--muted);font-weight:400}
.results{margin-top:14px;display:grid;gap:10px}
.res{display:block;background:var(--white);border:1px solid var(--line);border-left:4px solid var(--line);border-radius:4px;padding:14px 18px;text-decoration:none}
.res:hover{border-left-color:var(--blue);background:#FBFDFF}
.res h3{margin:0;font-size:16px;color:var(--navy);line-height:1.35}
.badge{display:inline-block;font-size:11.5px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;border-radius:3px;padding:2px 8px;background:var(--sky);color:var(--navy);white-space:nowrap}
.badge.alt{background:var(--navy);color:var(--white)}
.badge.warn{background:#FFF4D6;color:#7A5200}
.meta{display:flex;gap:4px 16px;flex-wrap:wrap;align-items:center;font-size:13px;color:var(--muted);margin:7px 0 0}
.meta span + span::before{content:"";display:inline-block;width:3px;height:3px;border-radius:50%;background:var(--sky-2);margin-right:16px;vertical-align:middle;margin-left:-10px}
.meta .badge + span::before{display:none}
.res p{margin:8px 0 0;color:var(--grey);font-size:14px}
mark{background:var(--sky-2);color:inherit;border-radius:2px;padding:0 2px}
.empty{text-align:center;padding:30px 20px;color:var(--muted)}
.empty b{display:block;color:var(--navy);font-size:17px;margin-bottom:6px}
.didyou{margin-top:12px;font-size:16px}
.didyou a{color:var(--blue-dark);font-weight:700}
.pages{display:flex;gap:4px;justify-content:center;flex-wrap:wrap;margin-top:18px}
.pages a,.pages span{min-width:38px;text-align:center;padding:7px 10px;border-radius:3px;text-decoration:none;background:var(--white);color:var(--navy);border:1px solid var(--line)}
.pages span.on{background:var(--navy);color:var(--white);border-color:var(--navy)}
.pages a:hover{background:var(--sky)}

/* ---------- carte covoiturage ---------- */
.ride{display:grid;grid-template-columns:92px minmax(0,1fr) 108px;background:var(--white);border:1px solid var(--line);border-radius:4px;text-decoration:none;overflow:hidden}
.ride:hover{border-color:var(--blue)}
.ride .time{background:var(--navy);color:var(--white);display:flex;flex-direction:column;align-items:center;justify-content:center;padding:12px 6px;text-align:center}
.ride .time b{font-size:24px;line-height:1;letter-spacing:-.5px}
.ride .time span{font-size:10.5px;text-transform:uppercase;letter-spacing:1px;color:#AEB6DD;margin-top:5px}
.ride .time.back{background:var(--blue-dark)}
.ride .time.back span{color:#D8EEFA}
.ride .body{padding:12px 16px;min-width:0}
.ride h3{margin:6px 0 0;font-size:16px;color:var(--navy);line-height:1.3}
.ride h3 i{font-style:normal;color:var(--blue-dark);padding:0 4px}
.ride .price{border-left:1px solid var(--line-2);display:flex;flex-direction:column;align-items:center;justify-content:center;padding:10px;text-align:center}
.ride .price b{font-size:21px;color:var(--navy);line-height:1}
.ride .price span{font-size:11.5px;color:var(--muted);margin-top:4px}
@media (max-width:560px){.ride{grid-template-columns:72px minmax(0,1fr)}.ride .price{display:none}}

/* ---------- carte logement ---------- */
.home{display:grid;grid-template-columns:132px minmax(0,1fr);background:var(--white);border:1px solid var(--line);border-radius:4px;text-decoration:none;overflow:hidden}
.home:hover{border-color:var(--blue)}
.home .rent{background:var(--sky);border-right:1px solid var(--line);display:flex;flex-direction:column;align-items:center;justify-content:center;padding:12px 8px;text-align:center}
.home .rent b{font-size:25px;color:var(--navy);line-height:1;letter-spacing:-.5px}
.home .rent span{font-size:11.5px;color:var(--blue-dark);font-weight:700;margin-top:5px;text-transform:uppercase;letter-spacing:.6px}
.home .rent small{font-size:11.5px;color:var(--muted);margin-top:4px}
.home .body{padding:12px 16px;min-width:0}
.home h3{margin:6px 0 0;font-size:16px;color:var(--navy);line-height:1.3}
.home .where{color:var(--muted);font-size:13.5px;margin-top:2px}
.chips{display:flex;gap:6px;flex-wrap:wrap;margin-top:9px}
.chip{font-size:12.5px;color:var(--navy);background:var(--bg);border:1px solid var(--line-2);border-radius:3px;padding:2px 8px}
@media (max-width:560px){.home{grid-template-columns:1fr}.home .rent{border-right:0;border-bottom:1px solid var(--line);flex-direction:row;gap:10px}}

/* ---------- filtres ---------- */
.filters{display:grid;gap:12px;min-width:0}
.filters label{display:grid;gap:4px;font-size:12px;font-weight:700;color:var(--navy);text-transform:uppercase;letter-spacing:.6px}
.filters select,.filters input{width:100%;min-width:0;border:1px solid var(--line);border-radius:3px;padding:9px 10px;background:var(--white);color:var(--grey);font-weight:400;text-transform:none;letter-spacing:0;font-size:14px}
.filters select:focus,.filters input:focus{outline:2px solid var(--blue);border-color:transparent}
.filters .check{display:flex;align-items:center;gap:8px;text-transform:none;letter-spacing:0;font-weight:600;font-size:14px}
.filters .check input{width:auto}
.filters .check{min-width:0}
.filters .reset{text-align:center;font-size:13px;color:var(--muted)}

/* ---------- barre latérale ---------- */
.hist{list-style:none;margin:0;padding:0}
.hist a{display:flex;justify-content:space-between;gap:8px;border-radius:3px;padding:7px 8px;text-decoration:none}
.hist a:hover{background:var(--sky)}
.hist a span:first-child{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.hist .n{flex:none;color:var(--muted);font-size:13px}
.tips{font-size:13px;color:var(--muted);margin:0;padding-left:18px}
.tips li{margin:4px 0}

/* ---------- fiche ---------- */
.back{display:table;margin-bottom:14px;text-decoration:none;color:var(--blue-dark);font-weight:700;font-size:14px}
.back:hover{text-decoration:underline}
.doc h2{margin:10px 0 14px;font-size:24px;line-height:1.3;letter-spacing:-.3px}
.facts{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:1px;margin:0 0 20px;background:var(--line);border:1px solid var(--line);border-radius:4px;overflow:hidden}
.facts div{background:var(--white);padding:10px 14px}
.facts dt{font-size:11px;text-transform:uppercase;letter-spacing:.8px;color:var(--muted);font-weight:700}
.facts dd{margin:3px 0 0;font-weight:600;color:var(--navy);font-size:15px}
.facts div.key{background:var(--navy)}
.facts div.key dt{color:#AEB6DD}
.facts div.key dd{color:var(--white);font-size:20px}
.doc .text p{margin:0 0 12px;font-size:16px;line-height:1.65}
.alert{border-radius:4px;padding:12px 14px;margin-bottom:16px;font-size:14px;border-left:4px solid}
.alert.good{background:var(--sky);color:var(--navy);border-left-color:var(--blue)}
.alert.bad{background:var(--red-soft);color:var(--red);border-left-color:var(--red)}
.alert a{font-weight:700}

/* ---------- formulaire ---------- */
.form{display:grid;gap:14px}
.form label{display:grid;gap:5px;font-weight:700;font-size:13.5px;color:var(--navy)}
.form label small{font-weight:400;color:var(--muted)}
.form input,.form select,.form textarea{border:1px solid var(--line);border-radius:3px;padding:10px 12px;background:var(--white);color:var(--grey);font-weight:400}
.form textarea{min-height:130px;resize:vertical}
.form input:focus,.form select:focus,.form textarea:focus{outline:2px solid var(--blue);border-color:transparent}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:14px}
@media (max-width:640px){.row2,.row3{grid-template-columns:1fr}}
.form fieldset{border:1px solid var(--line);border-radius:4px;padding:14px 16px;display:grid;gap:14px;margin:0}
.form legend{font-size:11.5px;font-weight:700;letter-spacing:.9px;text-transform:uppercase;color:var(--blue-dark);padding:0 6px}

/* ---------- pied de page ---------- */
footer{background:var(--navy-deep);color:#AEB6DD;font-size:12.5px;padding:22px 0 28px;line-height:1.7;border-top:4px solid var(--blue)}
footer b{color:var(--white)}

/* ---------- nouvelle direction artistique : campus / éditorial ----------
   Palette limitée, contrastes francs et filets fins : pas de dégradés ni d'effets gadget. */
:root{
  --navy:#142344; --navy-2:#1D3560; --navy-3:#34547E; --navy-deep:#101B33;
  --blue:#54B7E8; --blue-dark:#237EAE; --sky:#E6F3FA; --sky-2:#C9E6F5;
  --grey:#26364B; --muted:#66788D; --white:#FFFFFF;
  --bg:#EAF3F8; --line:#D1E0EA; --line-2:#E7EFF4;
}
body{background:var(--bg);color:var(--grey);font-family:Inter,"Segoe UI",Arial,sans-serif}
.wrap{max-width:1200px;padding-left:26px;padding-right:26px}
.bar{background:var(--navy);border-bottom:1px solid #304568}
.bar .wrap{min-height:76px}
.brand{gap:13px}
.mark{width:43px;height:43px;background:var(--blue);color:var(--navy);border:0;border-radius:0;font-size:20px}
.brand b{color:#fff;font-size:18px;letter-spacing:.1px}
.brand small{color:#B9C9DC;font-size:10.5px;letter-spacing:.55px;text-transform:uppercase}
.nav{gap:7px}
.nav a{color:#D7E4F0;padding:26px 11px 22px;font-size:13px;letter-spacing:.15px;border-bottom-width:3px}
.nav a:hover{color:#fff;border-bottom-color:#6EC7F1}
.nav a.on{color:#fff;border-bottom-color:var(--blue)}
.nav a.cta{background:var(--blue);color:var(--navy);font-weight:800;padding:10px 16px;border-radius:2px;margin-left:5px}
.nav a.cta:hover{background:#8AD5F5}
.band{background:var(--navy);color:#fff;padding:36px 0 66px;position:relative;border-top:1px solid #304568}
.band:after{content:"";display:block;position:absolute;left:0;right:0;bottom:0;height:5px;background:var(--blue)}
.band h1{font-family:Georgia,"Times New Roman",serif;font-size:clamp(30px,4.2vw,46px);font-weight:500;line-height:1.08;letter-spacing:-.8px;max-width:720px;margin:0 0 10px}
.band p{color:#C4D6E8;font-size:15px;max-width:650px;margin:0 0 22px}
.search{max-width:900px;border-radius:2px;border:1px solid #D6E6F0;box-shadow:none;min-height:58px}
.search input{padding:16px 18px;font-size:15px}
.search select{background:#F2F8FB;color:var(--navy);max-width:210px}
.search button{background:var(--blue);color:var(--navy);font-size:13px;text-transform:uppercase;letter-spacing:.65px;padding:0 25px}
.search button:hover{background:#8AD5F5}
.sugg{margin-top:15px;gap:7px 15px}
.sugg span{color:#8FA8C3;font-size:10px}
.sugg a{color:#D5E5F1;border-bottom-color:#496383;font-size:12px}
.sugg a:hover{color:#8AD5F5}
main{margin-top:-34px;padding-bottom:58px;position:relative;z-index:1}
.grid{grid-template-columns:minmax(0,1fr) 286px;gap:24px}
.panel{border:1px solid var(--line);border-radius:2px;padding:23px 24px;box-shadow:0 2px 8px rgba(20,35,68,.035)}
.panel.top{border-top:3px solid var(--blue)}
.panel h2{font-family:Georgia,"Times New Roman",serif;font-size:24px;font-weight:500;letter-spacing:-.35px}
.panel h3{font-size:15px;letter-spacing:.1px}
.label{color:var(--blue-dark);font-size:10px;letter-spacing:1.2px}
.muted{color:var(--muted)}
.services{grid-template-columns:1.12fr .88fr;gap:14px;margin-bottom:18px}
.service{border:1px solid var(--line);border-top:0;border-radius:2px;padding:22px 23px;background:#fff;position:relative}
.service:before{content:"";display:block;height:4px;background:var(--blue);position:absolute;left:0;right:0;top:0}
.service.alt{background:#DDEFF8;border-color:#C5DFED}
.service.alt:before{background:var(--navy)}
.service h2{font-family:Georgia,"Times New Roman",serif;font-size:24px;font-weight:500;line-height:1.15;margin:2px 0 7px}
.service .sub{font-size:13px;line-height:1.5;margin-bottom:14px}
.mini{padding:11px 0;border-top:1px solid rgba(20,35,68,.11);font-size:13px}
.mini b{font-size:13px;color:var(--navy)}
.mini small{font-size:11.5px;margin-top:3px}
.mini span.r{font-size:13px;color:var(--blue-dark)}
.service .more{margin-top:15px;color:var(--blue-dark);font-size:12px;text-transform:uppercase;letter-spacing:.55px}
.service.alt .more{color:var(--navy)}
.cats{grid-template-columns:repeat(auto-fill,minmax(185px,1fr));gap:0;margin-top:18px;border-top:1px solid var(--line)}
.cat{border:0;border-bottom:1px solid var(--line);border-left:0;border-radius:0;padding:14px 12px;background:transparent}
.cat:hover{background:var(--sky);border-left:0}
.cat b{font-size:13px}
.cat small{font-size:11.5px}
.btn{background:var(--blue);color:var(--navy);border-radius:2px;padding:11px 17px;font-size:12px;text-transform:uppercase;letter-spacing:.45px}
.btn:hover{background:#8AD5F5}
.btn.navy{background:var(--navy);color:#fff}
.btn.navy:hover{background:var(--navy-2)}
.btn.ghost{background:transparent;border:1px solid #9BB4C9;color:var(--navy)}
.btn.ghost:hover{background:var(--sky)}
.res,.ride,.home{border-radius:2px;box-shadow:none}
.res{padding:16px 18px}
.res:hover,.ride:hover,.home:hover{border-color:#7ABFE2;background:#FBFDFF}
.ride{grid-template-columns:94px minmax(0,1fr) 112px}
.ride .time{background:var(--navy);padding:14px 7px}
.ride .time.back{background:#287EAD}
.ride .time b{font-size:25px}
.ride .body{padding:14px 17px}
.ride h3{font-size:15px;font-weight:650}
.ride .price b{font-size:20px}
.badge{border-radius:2px;background:#DDF1FA;color:#17466B;font-size:10px;letter-spacing:.45px}
.badge.alt{background:var(--navy)}
.badge.warn{background:#FFF1D2;color:#79551B}
.filters select,.filters input,.form input,.form select,.form textarea{border-radius:2px;border-color:#CBDCE7}
.filters select:focus,.filters input:focus,.form input:focus,.form select:focus,.form textarea:focus{outline:2px solid #83C8E8}
.facts{border-radius:2px}
.facts div.key{background:var(--navy)}
.alert{border-radius:2px}
footer{background:var(--navy-deep);border-top:4px solid var(--blue);color:#B9C9DC;padding:26px 0 30px}
@media(max-width:900px){.grid{grid-template-columns:1fr}.services{grid-template-columns:1fr 1fr}}
@media(max-width:760px){.bar .wrap{padding-top:12px;padding-bottom:8px}.nav{width:100%;justify-content:flex-start}.nav a{padding:10px 8px}.nav a.cta{margin-left:auto}.band{padding:28px 0 55px}.wrap{padding-left:17px;padding-right:17px}}
@media(max-width:620px){.services{grid-template-columns:1fr}.band h1{font-size:33px}.search{flex-wrap:wrap}.search input{flex-basis:100%;min-height:52px}.search select{display:block;flex:1;max-width:none;min-height:46px}.search button{min-height:46px}.ride{grid-template-columns:72px minmax(0,1fr)}.ride .price{display:none}}
)CSS";
}

} // namespace ensab
