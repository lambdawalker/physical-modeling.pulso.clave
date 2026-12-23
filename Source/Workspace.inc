// SPDX-License-Identifier: MIT
// Product geometry and parameter policy shared by the plug-in, WebAssembly and SDL.
static pm::ui::NativeWorkspace makeWorkspace(){
    return pm::ui::NativeWorkspace{{650,66,470,524},{16,84,628,44},{16,128,628,444},590,42,false};
}
static void configureWorkspace(pm::ui::NativeWorkspace& native,Workshop& wk,pm::ui::Canvas<> canvas){
    native.mapRight=true;
#ifdef PULSO_BROWSER_UI
    if(pm::ui::browser::sceneOnly){native.setView(canvas,false);return;}
#endif
    native.setView(canvas,wk.stripVisible()&&!wk.studioPanel.open&&!wk.compact&&!wk.choosingStock);
}
static void populateWorkspace(pm::ui::NativeWorkspace& native,Workshop& wk){
    native.catalog.clear();
    const int page=wk.page;
    // Keep structural selections, stock pickers and commands on their own panels.
    auto add=[&](int i,const char* category){
        if(i<0||i>=total||meter(i)||canonical::retired(i)||discrete(i))return;
        auto k=spec(i);if(!k.name)return;
        int v=variationFor(wk.bell,i);if(v>=0&&canonical::retired(v))v=-1;
        native.add({i,v,wk.controller(i),v>=0?wk.controller(v):-1,k.name,category,{},wk.a[i],k.low,k.high,k.start,v>=0?wk.a[v]:0,wk.units(i)});
    };
    wk.page=0;for(int f:Workshop::playFields)add(wk.base()+f,"Play");
    const char* names[]={"Play","Body","Implement","Player","Mix","Groove","Library","Mount","Texture","Mics","Room","Arrange"};
    for(int j:{1,2,3,4,5,7,8,9,10,11}){wk.page=j;for(int row=0;row<7;++row)add(wk.id(row),names[j]);}
    wk.page=page;
    native.filter();
}
