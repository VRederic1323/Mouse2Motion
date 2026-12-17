#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
int main(int argc,char **argv){
    lua_State* L=luaL_newstate();
    if(!L || argc<2)return 2;
    for(int i=1;i<argc;i++){
        if(luaL_loadfilex(L,argv[i],"t")){
            fprintf(stderr,"%s\n",lua_tostring(L,-1));
            lua_close(L);return 1;
        }
        lua_pop(L,1);
    }
    printf("%s: %d scripts parsed\n",LUA_VERSION,argc-1);
    luaL_openlibs(L);
    if(luaL_dofile(L,"TestRay.lua")){
        fprintf(stderr,"%s\n",lua_tostring(L,-1));
        lua_close(L);return 1;
    }
    lua_close(L);
}
