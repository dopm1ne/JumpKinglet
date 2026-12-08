#include "reference_audit.hpp"
#include "reference_replay.hpp"
#include "physics_probes.hpp"

namespace diagnostic {
bool runReferenceAudit(ReferenceAuditContext& ctx){
    using namespace platformer;
    auto& io=ctx.io;
    FILE* summary=io.open("jk-diag253-status.csv","w");
    if(!summary)return false;
    bool ok=io.print(summary,"suite,status,detail\n")>=0;
    auto row=[&](const char* n,const char* status,const char* detail){
        ok=(io.print(summary,"%s,%s,%s\n",n,status,detail)>=0)&&ok;
        ok=(io.flush(summary)==0)&&ok;
    };
    auto finish=[&](bool result){return (io.close(summary)==0)&&ok&&result;};
    FILE* ref=io.open("data/reference253.bin","rb");
    replay253::Header h{};
    const bool loaded=ref&&(ctx.referenceReady?
        replay253::headerMatches(ref,h,ctx.reference):replay253::header(ref,h,ctx.reference));
    if(!loaded){
        row("reference","blocked","missing invalid or changed PC reference");
        if(ctx.lifecycle)ctx.lifecycle("reference253",ref?"invalid_or_changed":"open_failed");
        if(ref)io.close(ref);
        return finish(false);
    }
    // Never compare the PC masks to themselves: the gameplay candidate may
    // already point at reference. Baseline geometry is the imported sidecar.
    for(int k=7;k<Terrain12::Count;++k)ctx.reference.rows[k]=ctx.imported.rows[k];
    ctx.referenceReady=true;
    auto actual=ctx.actual;
    actual.terrain12=&ctx.imported;actual.rows=ctx.imported.rows[0].data();
    actual.parity253=false;actual.slopeFidelity022=false;actual.controlProfile11=true;
    auto candidate=actual;
    candidate.parity253=true;candidate.slopeFidelity022=true;
    candidate.terrain12=&ctx.reference;candidate.rows=ctx.reference.rows[0].data();
    if(FILE* g=io.open("jk-diag253-geometry.csv","w")){
        replay253::geometry(g,ctx.reference,ctx.imported);
        const bool closed=io.close(g)==0;ok=closed&&ok;
        row("geometry",closed?"observed":"error","independent imported and PC masks");
    }else{ok=false;row("geometry","error","cannot write CSV");}
    if(FILE* support=io.open("jk-diag254-support.csv","w")){
        const bool all=replay253::support254(support,candidate);
        const bool closed=io.close(support)==0;ok=closed&&ok;
        row("support",!closed?"error":all?"all_screens_supported":"missing_support","local support points only; not a playable route");
    }else{ok=false;row("support","error","cannot write CSV");}
    if(FILE* probes=io.open("jk-diag253-probes.csv","w")){
        probes253::run(probes);const bool closed=io.close(probes)==0;ok=closed&&ok;
        row("probes",closed?"observed":"error","synthetic invariants not original trajectory equivalence");
    }else{ok=false;row("probes","error","cannot write CSV");}
    FILE* report=io.open("jk-diag253-parity.csv","w");
    FILE* trace=io.open("jk-diag253-ticks.csv","w");
    bool processed=report&&trace&&replay253::suite(ref,h,actual,candidate,report,trace,ctx.cancel,ctx.progress);
    if(report){const bool closed=io.close(report)==0;processed=closed&&processed;}
    if(trace){const bool closed=io.close(trace)==0;processed=closed&&processed;}
    const bool inputClosed=io.close(ref)==0;processed=inputClosed&&processed;
    row("replay",processed?"processed":ctx.cancel&&ctx.cancel()?"cancelled":"error","independent seeds and jump input; inspect per-case CSV");
    row("campaign_completion","blocked","requires complete human playthrough or verified full route replay");
    row("surface_parity","partial","inspect valid samples and invalid seed counts separately");
    row("report",processed&&ok?"processed":"incomplete","processed does not mean all tests pass");
    return finish(processed);
}
}
